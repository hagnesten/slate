#include "comp/footage/footage.h"
#include "media/images/png/png.h"
#include "media/images/jpeg/jpeg.h"
#include "media/sound/wav/wav.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool comp::footage_load ( footage& into, const char* path ) {
	base::list < uint8_t > file;
	media::picture image;

	into.path = base::text ( path );
	into.missing = true;

	if ( !host::read_file ( path, file ) )
		return false;

	if ( media::wav_is ( file.data ( ), file.count ( ) ) ) {
		media::sound read;
		media::sound paired;

		if ( !media::wav_read ( file.data ( ), file.count ( ), read ) || read.samples.empty ( ) )
			return false;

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

		into.missing = false;

		return true;
	}

	if ( !( media::jpeg_is ( file.data ( ), file.count ( ) ) ? media::jpeg_read ( file.data ( ), file.count ( ), image ) : media::png_read ( file.data ( ), file.count ( ), image ) ) || image.width < 1 || image.height < 1 )
		return false;

	draw::canvas_size ( into.pixels, image.width, image.height );

	for ( int32_t i = 0; i < image.width * image.height; i++ ) {
		float alpha = static_cast < float > ( image.rgba [ i * 4 + 3 ] ) / 255.0f;

		into.pixels.rgba [ i * 4 ] = draw::to_linear ( static_cast < float > ( image.rgba [ i * 4 ] ) / 255.0f ) * alpha;
		into.pixels.rgba [ i * 4 + 1 ] = draw::to_linear ( static_cast < float > ( image.rgba [ i * 4 + 1 ] ) / 255.0f ) * alpha;
		into.pixels.rgba [ i * 4 + 2 ] = draw::to_linear ( static_cast < float > ( image.rgba [ i * 4 + 2 ] ) / 255.0f ) * alpha;
		into.pixels.rgba [ i * 4 + 3 ] = alpha;
	}

	into.missing = false;

	return true;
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