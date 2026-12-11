#include "studio/capture/capture.h"
#include "media/images/png/png.h"
#include "host/files/files.h"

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