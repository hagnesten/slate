#include "actions/render_actions/render_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/compose/compose.h"
#include "media/images/png/png.h"
#include "host/files/files.h"
#include "base/base64/base64.h"
#include "base/math/math.h"

bool actions::render_frame ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	draw::canvas frame;
	media::picture image;
	base::list < uint8_t > file;

	if ( !in )
		return false;

	double number = base::json_number ( args, "frame", -1.0 );
	double time = base::clamp ( number >= 0.0 ? number / in->rate : base::json_number ( args, "time", in->time ), 0.0, in->duration );
	const char* path = base::json_text ( args, "path", "" );

	comp::compose_frame ( *in, time, frame );
	image.width = frame.width;
	image.height = frame.height;
	draw::canvas_pack ( frame, image.rgba );

	if ( !media::png_write ( image, true, file ) ) {
		error.add ( "could not encode the frame" );

		return false;
	}

	if ( path [ 0 ] && !host::write_file ( path, file.data ( ), file.count ( ) ) ) {
		error.add ( "could not write " ).add ( path );

		return false;
	}

	base::json_put ( result, "comp", in->name.get ( ) );
	base::json_put ( result, "time", time );
	base::json_put ( result, "width", static_cast < double > ( frame.width ) );
	base::json_put ( result, "height", static_cast < double > ( frame.height ) );

	if ( path [ 0 ] )
		base::json_put ( result, "path", path );

	if ( base::json_flag ( args, "inline", !path [ 0 ] ) ) {
		base::writer packed;

		base::base64_write ( file.data ( ), file.count ( ), packed );
		base::json_put ( result, "image_png", packed.get ( ) );
	}

	return true;
}

bool actions::render_pixel ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	draw::canvas frame;

	if ( !in )
		return false;

	int32_t x = static_cast < int32_t > ( base::json_number ( args, "x", 0.0 ) );
	int32_t y = static_cast < int32_t > ( base::json_number ( args, "y", 0.0 ) );
	double time = base::clamp ( base::json_number ( args, "time", in->time ), 0.0, in->duration );

	if ( x < 0 || y < 0 || x >= in->width || y >= in->height ) {
		error.add ( "the point is outside the composition" );

		return false;
	}

	comp::compose_frame ( *in, time, frame );

	uint32_t pixel = draw::canvas_pixel ( frame, x, y );
	base::writer hex;

	hex.add ( "#" ).hex ( pixel & 0xFFFFFFu, 6 );
	base::json_put ( result, "color", hex.get ( ) );
	base::json_put ( result, "alpha", static_cast < double > ( pixel >> 24 ) / 255.0 );

	return true;
}

void actions::render_actions_add ( ) {
	action& frame = registry_add ( "render_frame", "Render frame", "Composition", "Renders one frame of a composition to a PNG file, or returns the picture to the caller when no path is given.", render_frame, false );

	with_text ( frame, "comp", false, "Composition name; the open one when left out" );
	with_number ( frame, "time", false, "Time in seconds; the playhead when left out" );
	with_number ( frame, "frame", false, "Frame number, starting at 0" );
	with_text ( frame, "path", false, "PNG file to write" );
	with_flag ( frame, "inline", false, "Return the picture itself; on by default when there is no path" );

	action& pixel = registry_add ( "render_pixel", "Read pixel", "Composition", "Reads the color of one pixel of a rendered frame, for checking results without looking at a picture.", render_pixel, false );

	with_text ( pixel, "comp", false, "Composition name; the open one when left out" );
	with_number ( pixel, "x", true, "Pixels from the left" );
	with_number ( pixel, "y", true, "Pixels from the top" );
	with_number ( pixel, "time", false, "Time in seconds; the playhead when left out" );
}