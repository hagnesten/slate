#include "comp/footage/footage.h"
#include "media/images/png/png.h"
#include "media/images/jpeg/jpeg.h"
#include "media/sound/wav/wav.h"
#include "media/sound/flac/flac.h"
#include "media/images/gif_read/gif_read.h"
#include "media/images/tiff/tiff.h"
#include "media/images/exr/exr.h"
#include "media/images/psd/psd.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

base::list < comp::footage_shown > comp::footage_cache_now;

int32_t comp::footage_cache_next = 0;

void comp::footage_fill ( const media::picture& from, draw::canvas& out ) {
	float decode [ 256 ];

	for ( int32_t i = 0; i < 256; i++ )
		decode [ i ] = draw::to_linear ( static_cast < float > ( i ) / 255.0f );

	draw::canvas_size ( out, from.width, from.height );

	for ( int32_t i = 0; i < from.width * from.height; i++ ) {
		float alpha = static_cast < float > ( from.rgba [ i * 4 + 3 ] ) / 255.0f;

		out.rgba [ i * 4 ] = decode [ from.rgba [ i * 4 ] ] * alpha;
		out.rgba [ i * 4 + 1 ] = decode [ from.rgba [ i * 4 + 1 ] ] * alpha;
		out.rgba [ i * 4 + 2 ] = decode [ from.rgba [ i * 4 + 2 ] ] * alpha;
		out.rgba [ i * 4 + 3 ] = alpha;
	}
}

void comp::footage_hear ( footage& into, const media::sound& read ) {
	media::sound paired;

	into.heard_rate = read.rate;
	into.heard_channels = read.channels;
	media::sound_stereo ( read, paired );
	media::sound_resample ( paired, footage_rate, into.audio );
	into.peaks.clear ( );
	into.peaks.resize ( ( media::sound_frames ( into.audio ) + footage_peak_span - 1 ) / footage_peak_span );

	for ( int32_t i = 0; i < into.audio.samples.count ( ); i++ ) {
		float& peak = into.peaks [ i / 2 / footage_peak_span ];
		float value = into.audio.samples [ i ];

		peak = base::most ( peak, value < 0.0f ? -value : value );
	}
}

bool comp::footage_load ( footage& into, const char* path ) {
	base::list < uint8_t > file;
	media::picture image;

	into.path = base::text ( path );
	into.missing = true;
	footage_cache_now.clear ( );

	if ( !host::read_file ( path, file ) )
		return false;

	bool lossless = media::flac_is ( file.data ( ), file.count ( ) );

	if ( lossless || media::wav_is ( file.data ( ), file.count ( ) ) ) {
		media::sound read;

		if ( !( lossless ? media::flac_read ( file.data ( ), file.count ( ), read ) : media::wav_read ( file.data ( ), file.count ( ), read ) ) || read.samples.empty ( ) )
			return false;

		footage_hear ( into, read );
		into.missing = false;

		return true;
	}

	if ( media::gif_is ( file.data ( ), file.count ( ) ) ) {
		if ( !media::gif_read ( file.data ( ), file.count ( ), into.film ) || !media::film_picture ( into.film, 0, image ) ) {
			into.film = media::film { };

			return false;
		}

		if ( into.film.frames.count ( ) == 1 )
			into.film.frames.clear ( );

		footage_fill ( image, into.pixels );
		into.missing = false;

		return true;
	}

	bool quick = media::mov_is ( file.data ( ), file.count ( ) );
	bool boxed = media::mkv_is ( file.data ( ), file.count ( ) );

	if ( quick || boxed || media::avi_is ( file.data ( ), file.count ( ) ) ) {
		into.film.file = static_cast < base::list < uint8_t >&& > ( file );

		if ( !( boxed ? media::mkv_read ( into.film ) : quick ? media::mov_read ( into.film ) : media::avi_read ( into.film ) ) || !media::film_picture ( into.film, 0, image ) ) {
			into.film = media::film { };

			return false;
		}

		if ( !into.film.audio.samples.empty ( ) )
			footage_hear ( into, into.film.audio );

		into.film.audio = media::sound { };
		into.film.audio.samples.clear ( );
		footage_fill ( image, into.pixels );
		into.missing = false;

		return true;
	}

	if ( file.count ( ) > 4 && file [ 0 ] != 0x89 && !media::jpeg_is ( file.data ( ), file.count ( ) ) && media::cube_is ( file.data ( ), file.count ( ) ) ) {
		if ( !media::cube_read ( file.data ( ), file.count ( ), into.look ) )
			return false;

		into.missing = false;

		return true;
	}

	if ( media::exr_is ( file.data ( ), file.count ( ) ) ) {
		if ( !media::exr_read ( file.data ( ), file.count ( ), into.pixels.width, into.pixels.height, into.pixels.rgba ) )
			return false;

		into.missing = false;

		return true;
	}

	bool read = media::jpeg_is ( file.data ( ), file.count ( ) ) ? media::jpeg_read ( file.data ( ), file.count ( ), image ) : media::psd_is ( file.data ( ), file.count ( ) ) ? media::psd_read ( file.data ( ), file.count ( ), image ) :media::tiff_is ( file.data ( ), file.count ( ) ) ? media::tiff_read ( file.data ( ), file.count ( ), image ) : media::png_read ( file.data ( ), file.count ( ), image );

	if ( !read || image.width < 1 || image.height < 1 )
		return false;

	footage_fill ( image, into.pixels );
	into.missing = false;

	return true;
}

double comp::footage_length ( const footage& from ) {
	if ( !from.film.frames.empty ( ) && from.film.rate > 0.0 )
		return static_cast < double > ( from.film.frames.count ( ) ) / from.film.rate;

	return media::sound_length ( from.audio );
}

const draw::canvas& comp::footage_frame ( const footage& from, double seconds ) {
	media::picture image;

	if ( from.film.frames.empty ( ) )
		return from.pixels;

	int32_t frame = base::clamp ( static_cast < int32_t > ( base::most ( seconds, 0.0 ) * from.film.rate + 0.0001 ), 0, from.film.frames.count ( ) - 1 );

	for ( const footage_shown& each : footage_cache_now )
		if ( each.id == from.id && each.frame == frame )
			return each.pixels;

	if ( footage_cache_now.count ( ) < footage_kept )
		footage_cache_now.emplace ( );

	footage_shown& slot = footage_cache_now [ footage_cache_next % footage_cache_now.count ( ) ];

	footage_cache_next = ( footage_cache_next + 1 ) % footage_kept;
	slot.id = from.id;
	slot.frame = frame;

	if ( media::film_picture ( from.film, frame, image ) && image.width == from.film.width && image.height == from.film.height ) {
		footage_fill ( image, slot.pixels );
	} else {
		slot.pixels.width = from.pixels.width;
		slot.pixels.height = from.pixels.height;
		slot.pixels.rgba = from.pixels.rgba;
	}

	return slot.pixels;
}

float comp::footage_peak ( const footage& from, double begin, double end ) {
	double per_second = static_cast < double > ( footage_rate ) / static_cast < double > ( footage_peak_span );
	int32_t first = static_cast < int32_t > ( base::most ( begin, 0.0 ) * per_second );
	int32_t last = static_cast < int32_t > ( base::most ( end, 0.0 ) * per_second );
	float peak = 0.0f;

	for ( int32_t i = first; i <= last && i < from.peaks.count ( ); i++ )
		peak = base::most ( peak, from.peaks [ i ] );

	return peak;
}

void comp::footage_name ( const char* path, base::text& out ) {
	int32_t begin = 0;

	for ( int32_t i = 0; path [ i ]; i++ )
		if ( path [ i ] == '/' || path [ i ] == '\\' )
			begin = i + 1;

	out = base::text ( path + begin );
}

void comp::footage_write ( const footage& from, base::json& out ) {
	base::json_put ( out, "id", static_cast < double > ( from.id ) );
	base::json_put ( out, "name", from.name.get ( ) );
	base::json_put ( out, "path", from.path.get ( ) );
}

void comp::footage_read ( const base::json& from, footage& out ) {
	out = footage { };
	out.id = static_cast < uint64_t > ( base::json_number ( from, "id", 0.0 ) );
	footage_load ( out, base::json_text ( from, "path", "" ) );
	out.name = base::text ( base::json_text ( from, "name", "" ) );
}