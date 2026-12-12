#include "comp/footage/footage.h"
#include "media/images/png/png.h"
#include "media/images/jpeg/jpeg.h"
#include "host/files/files.h"
#include "base/strings/strings.h"

bool comp::footage_load ( footage& into, const char* path ) {
	base::list < uint8_t > file;
	media::picture image;

	into.path = base::text ( path );
	into.missing = true;

	if ( !host::read_file ( path, file ) )
		return false;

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