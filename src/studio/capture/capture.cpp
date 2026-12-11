#include "studio/capture/capture.h"
#include "studio/frame/frame.h"
#include "studio/stage/stage.h"
#include "media/images/png/png.h"
#include "host/files/files.h"
#include "base/math/math.h"

bool studio::save_surface ( const draw::surface& from, const char* path ) {
	media::picture image;
	base::list < uint8_t > file;

	image.width = from.width;
	image.height = from.height;
	image.rgba.resize ( from.width * from.height * 4 );

	for ( int32_t i = 0; i < from.width * from.height; i++ ) {
		uint32_t pixel = from.pixels [ i ];

		image.rgba [ i * 4 ] = static_cast < uint8_t > ( pixel >> 16 );
		image.rgba [ i * 4 + 1 ] = static_cast < uint8_t > ( pixel >> 8 );
		image.rgba [ i * 4 + 2 ] = static_cast < uint8_t > ( pixel );
		image.rgba [ i * 4 + 3 ] = 255;
	}

	return media::png_write ( image, false, file ) && host::write_file ( path, file.data ( ), file.count ( ) );
}

void studio::capture_draw ( draw::surface& frame, int32_t width, int32_t height, double time ) {
	pointer nowhere;

	draw::surface_size ( frame, base::clamp ( width, 320, 16384 ), base::clamp ( height, 240, 16384 ) );
	stage_begin ( frame, nowhere, time );
	frame_draw ( );
	stage_end ( );
}

bool studio::capture_frame ( const char* path, int32_t width, int32_t height ) {
	draw::surface frame;

	capture_draw ( frame, width, height, 0.0 );
	capture_draw ( frame, width, height, 1.0 );
	capture_draw ( frame, width, height, 2.0 );

	return save_surface ( frame, path );
}