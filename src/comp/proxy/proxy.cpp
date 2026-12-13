#include "comp/proxy/proxy.h"
#include "media/video/avi/avi.h"
#include "media/images/jpeg/jpeg.h"
#include "media/spill/spill.h"
#include "host/files/files.h"
#include "base/math/math.h"

bool comp::footage_proxies_now = false;

void comp::proxy_shrink ( const draw::canvas& from, int32_t divide, draw::canvas& out ) {
	int32_t width = base::most ( from.width / divide, 1 );
	int32_t height = base::most ( from.height / divide, 1 );

	draw::canvas_size ( out, width, height );

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			float sum [ 4 ] = { };
			int32_t count = 0;

			for ( int32_t sy = y * divide; sy < base::least ( ( y + 1 ) * divide, from.height ); sy++ ) {
				for ( int32_t sx = x * divide; sx < base::least ( ( x + 1 ) * divide, from.width ); sx++ ) {
					const float* pixel = from.rgba.data ( ) + ( sy * from.width + sx ) * 4;

					for ( int32_t c = 0; c < 4; c++ )
						sum [ c ] += pixel [ c ];

					count++;
				}
			}

			float* into = out.rgba.data ( ) + ( y * width + x ) * 4;

			for ( int32_t c = 0; c < 4; c++ )
				into [ c ] = count > 0 ? sum [ c ] / static_cast < float > ( count ) : 0.0f;
		}
	}
}

bool comp::proxy_attach ( footage& into, const char* path ) {
	media::film read;

	if ( !host::read_file ( path, read.file ) || !media::avi_read ( read ) || read.frames.empty ( ) ) {
		proxy_drop ( into );

		return false;
	}

	into.proxy = static_cast < media::film&& > ( read );
	into.proxy_path = base::text ( path );

	for ( footage_shown& each : footage_cache_now )
		if ( each.id == into.id && each.proxy )
			each.id = 0;

	return true;
}

bool comp::proxy_make ( footage& from, int32_t divide, const char* path, base::writer& error ) {
	media::avi_writer movie;
	media::picture image;
	media::jpeg_choice choice;
	draw::canvas small;
	base::list < uint8_t > jpeg;

	if ( from.missing || from.film.frames.empty ( ) || from.film.rate <= 0.0 ) {
		error.add ( "'" ).add ( from.name.get ( ) ).add ( "' is not a movie; proxies are made for movie footage" );

		return false;
	}

	if ( divide != 2 && divide != 4 && divide != 8 ) {
		error.add ( "size must be half, quarter or eighth" );

		return false;
	}

	choice.quality = 80;
	media::avi_begin ( movie, base::most ( from.film.width / divide, 1 ), base::most ( from.film.height / divide, 1 ), from.film.rate, 0 );

	if ( !media::spill_start ( movie.disk, path ) ) {
		error.add ( "could not create '" ).add ( path ).add ( "'" );

		return false;
	}

	for ( int32_t i = 0; i < from.film.frames.count ( ); i++ ) {
		proxy_shrink ( footage_frame ( from, ( static_cast < double > ( i ) + 0.5 ) / from.film.rate ), divide, small );
		image.width = small.width;
		image.height = small.height;
		draw::canvas_pack ( small, image.rgba );
		jpeg.clear ( );

		if ( !media::jpeg_write ( image, choice, jpeg ) ) {
			error.add ( "could not encode proxy frame " ).number ( static_cast < int64_t > ( i ) );

			return false;
		}

		media::avi_frame ( movie, jpeg.data ( ), jpeg.count ( ) );
	}

	media::avi_end ( movie );

	if ( !media::spill_finish ( movie.disk, movie.file ) || !proxy_attach ( from, path ) ) {
		error.add ( "could not write '" ).add ( path ).add ( "'" );

		return false;
	}

	from.proxy_size = divide;

	return true;
}

void comp::proxy_drop ( footage& from ) {
	from.proxy = media::film ( );
	from.proxy_path = base::text ( );
	from.proxy_size = 0;
}

const draw::canvas* comp::footage_proxy_frame ( const footage& from, double seconds ) {
	media::picture image;

	if ( from.proxy.frames.empty ( ) || from.film.rate <= 0.0 )
		return nullptr;

	int32_t frame = base::clamp ( static_cast < int32_t > ( base::most ( seconds, 0.0 ) * from.film.rate + 0.0001 ), 0, from.proxy.frames.count ( ) - 1 );

	for ( const footage_shown& each : footage_cache_now )
		if ( each.id == from.id && each.frame == frame && each.proxy )
			return &each.pixels;

	if ( !media::film_picture ( from.proxy, frame, image ) )
		return nullptr;

	if ( footage_cache_now.count ( ) < footage_kept )
		footage_cache_now.emplace ( );

	footage_shown& slot = footage_cache_now [ footage_cache_next % footage_cache_now.count ( ) ];

	footage_cache_next = ( footage_cache_next + 1 ) % footage_kept;
	slot.id = from.id;
	slot.frame = frame;
	slot.proxy = true;
	slot.half = false;
	footage_fill ( image, slot.pixels, -1 );

	return &slot.pixels;
}