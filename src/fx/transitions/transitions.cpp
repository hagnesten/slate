#include "fx/transitions/transitions.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::transition_keep ( draw::canvas& picture, int32_t x, int32_t y, float keep ) {
	float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

	keep = base::clamp ( keep, 0.0f, 1.0f );

	for ( int32_t c = 0; c < 4; c++ )
		pixel [ c ] *= keep;
}

void fx::linear_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gone = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float angle = values [ 1 ] [ 0 ] * base::pi / 180.0f;
	float soft = base::most ( values [ 2 ] [ 0 ], 0.5f );
	float ax = base::cosine ( angle );
	float ay = base::sine ( angle );
	float half_w = static_cast < float > ( picture.width ) * 0.5f;
	float half_h = static_cast < float > ( picture.height ) * 0.5f;
	float span = base::absolute ( ax ) * half_w + base::absolute ( ay ) * half_h + soft;
	float edge = -span + gone * span * 2.0f;

	for ( int32_t y = 0; y < picture.height; y++ )
		for ( int32_t x = 0; x < picture.width; x++ )
			transition_keep ( picture, x, y, ( ( static_cast < float > ( x ) + 0.5f - half_w ) * ax + ( static_cast < float > ( y ) + 0.5f - half_h ) * ay - edge ) / soft + 0.5f );
}

void fx::radial_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gone = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float start = values [ 1 ] [ 0 ] * base::pi / 180.0f;
	float cx = static_cast < float > ( picture.width ) * values [ 2 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 2 ] [ 1 ] / 100.0f;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float turn = ( base::angle_of ( dx, -dy ) - start ) / ( 2.0f * base::pi );

			turn -= base::floor ( turn );
			transition_keep ( picture, x, y, gone >= 1.0f ? 0.0f : ( turn - gone ) * base::root ( dx * dx + dy * dy ) * 2.0f * base::pi + 0.5f );
		}
	}
}

void fx::iris_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gone = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float cx = static_cast < float > ( picture.width ) * values [ 1 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 1 ] [ 1 ] / 100.0f;
	float soft = base::most ( values [ 2 ] [ 0 ], 0.5f );
	float far_x = base::most ( cx, static_cast < float > ( picture.width ) - cx );
	float far_y = base::most ( cy, static_cast < float > ( picture.height ) - cy );
	float radius = ( base::root ( far_x * far_x + far_y * far_y ) + soft ) * ( 1.0f - gone ) - soft * 0.5f;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;

			transition_keep ( picture, x, y, ( radius - base::root ( dx * dx + dy * dy ) ) / soft + 0.5f );
		}
	}
}

void fx::blinds ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gone = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float wide = base::most ( values [ 1 ] [ 0 ], 2.0f );
	float angle = values [ 2 ] [ 0 ] * base::pi / 180.0f;
	float ax = base::cosine ( angle );
	float ay = base::sine ( angle );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float along = ( ( static_cast < float > ( x ) + 0.5f ) * ax + ( static_cast < float > ( y ) + 0.5f ) * ay ) / wide;

			transition_keep ( picture, x, y, gone >= 1.0f ? 0.0f : gone <= 0.0f ? 1.0f : ( along - base::floor ( along ) - gone ) * wide + 0.5f );
		}
	}
}

void fx::checker_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gone = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	int32_t cell = base::clamp ( static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), 2, 4096 );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			bool first = ( x / cell + y / cell ) % 2 == 0;
			float local = first ? gone * 2.0f : gone * 2.0f - 1.0f;
			float inside = static_cast < float > ( x % cell ) / static_cast < float > ( cell );

			transition_keep ( picture, x, y, local >= 1.0f ? 0.0f : local <= 0.0f ? 1.0f : ( inside - local ) * static_cast < float > ( cell ) + 0.5f );
		}
	}
}

void fx::dissolve ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gone = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	int32_t cell = base::clamp ( static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), 1, 1024 );
	uint32_t seed = static_cast < uint32_t > ( static_cast < int32_t > ( values [ 2 ] [ 0 ] ) );

	for ( int32_t y = 0; y < picture.height; y++ )
		for ( int32_t x = 0; x < picture.width; x++ )
			transition_keep ( picture, x, y, noise_at ( static_cast < uint32_t > ( x / cell ), static_cast < uint32_t > ( y / cell ), seed ) >= gone && gone < 1.0f ? 1.0f : 0.0f );
}

void fx::gradient_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gone = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float soft = base::most ( values [ 1 ] [ 0 ] / 100.0f, 0.001f );
	bool flipped = values [ 2 ] [ 0 ] >= 0.5f;
	float edge = -soft + gone * ( 1.0f + soft * 2.0f );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float rgb [ 3 ];

			if ( !color_get ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, rgb ) )
				continue;

			float light = flipped ? 1.0f - luma_of ( rgb ) : luma_of ( rgb );

			transition_keep ( picture, x, y, ( light - edge ) / soft + 0.5f );
		}
	}
}

void fx::slide ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float gone = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float angle = values [ 1 ] [ 0 ] * base::pi / 180.0f;
	float move_x = base::cosine ( angle ) * static_cast < float > ( picture.width ) * gone;
	float move_y = base::sine ( angle ) * static_cast < float > ( picture.height ) * gone;

	if ( gone <= 0.0f )
		return;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ )
		for ( int32_t x = 0; x < picture.width; x++ )
			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f - move_x, static_cast < float > ( y ) + 0.5f - move_y, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
}

void fx::barn_doors ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gone = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	bool upright = values [ 1 ] [ 0 ] >= 0.5f;
	float soft = base::most ( values [ 2 ] [ 0 ], 0.5f );
	float half = ( upright ? static_cast < float > ( picture.height ) : static_cast < float > ( picture.width ) ) * 0.5f;
	float open = ( half + soft ) * gone - soft * 0.5f;

	for ( int32_t y = 0; y < picture.height; y++ )
		for ( int32_t x = 0; x < picture.width; x++ )
			transition_keep ( picture, x, y, ( base::absolute ( ( upright ? static_cast < float > ( y ) : static_cast < float > ( x ) ) + 0.5f - half ) - open ) / soft + 0.5f );
}

void fx::transitions_add ( ) {
	with_number ( with_number ( with_number ( catalog_add ( "linear_wipe", "Linear wipe", "Transition", "Wipes the layer away along a straight edge at any angle.", linear_wipe ), "progress", 50.0f, 0.0f, 100.0f, "How much is wiped away, in percent" ), "angle", 0.0f, -3600.0f, 3600.0f, "Direction the edge travels, in degrees" ), "feather", 1.0f, 0.0f, 2000.0f, "Soft edge in pixels" );
	with_point ( with_number ( with_number ( catalog_add ( "radial_wipe", "Radial wipe", "Transition", "Wipes the layer away like a clock hand sweeping around a point.", radial_wipe ), "progress", 50.0f, 0.0f, 100.0f, "How much is wiped away, in percent" ), "start", 0.0f, -3600.0f, 3600.0f, "Angle the sweep starts from, in degrees" ), "center", 50.0f, 50.0f, "Center of the sweep, in percent" );
	with_number ( with_point ( with_number ( catalog_add ( "iris_wipe", "Iris wipe", "Transition", "Closes a circle in on a point until the layer is gone.", iris_wipe ), "progress", 50.0f, 0.0f, 100.0f, "How far the circle has closed, in percent" ), "center", 50.0f, 50.0f, "Center of the circle, in percent" ), "feather", 1.0f, 0.0f, 2000.0f, "Soft edge in pixels" );
	with_number ( with_number ( with_number ( catalog_add ( "blinds", "Venetian blinds", "Transition", "Wipes the layer away in parallel strips, like blinds turning.", blinds ), "progress", 50.0f, 0.0f, 100.0f, "How much is wiped away, in percent" ), "width", 40.0f, 2.0f, 4000.0f, "Strip width in pixels" ), "angle", 90.0f, -3600.0f, 3600.0f, "Direction across the strips, in degrees" );
	with_number ( with_number ( catalog_add ( "checker_wipe", "Checker wipe", "Transition", "Wipes the layer away square by square in a checkerboard, half the squares first.", checker_wipe ), "progress", 50.0f, 0.0f, 100.0f, "How much is wiped away, in percent" ), "size", 64.0f, 2.0f, 4096.0f, "Square size in pixels" );
	with_number ( with_number ( with_number ( catalog_add ( "dissolve", "Block dissolve", "Transition", "Makes the layer vanish in random blocks or single pixels.", dissolve ), "progress", 50.0f, 0.0f, 100.0f, "How much has vanished, in percent" ), "size", 1.0f, 1.0f, 1024.0f, "Block size in pixels; 1 dissolves pixel by pixel" ), "seed", 1.0f, 0.0f, 100000.0f, "Picks a different random pattern" );
	with_number ( with_number ( with_number ( catalog_add ( "gradient_wipe", "Gradient wipe", "Transition", "Wipes the layer away by its own brightness, darkest parts first.", gradient_wipe ), "progress", 50.0f, 0.0f, 100.0f, "How much is wiped away, in percent" ), "softness", 10.0f, 0.1f, 100.0f, "Soft edge in percent" ), "invert", 0.0f, 0.0f, 1.0f, "1 removes the brightest parts first" );
	with_number ( with_number ( catalog_add ( "slide", "Slide", "Transition", "Pushes the layer out of the frame in one direction.", slide ), "progress", 50.0f, 0.0f, 100.0f, "How far it has moved out, in percent" ), "angle", 0.0f, -3600.0f, 3600.0f, "Direction of travel in degrees" );
	with_number ( with_number ( with_number ( catalog_add ( "barn_doors", "Barn doors", "Transition", "Opens the layer from the middle outward, like two doors sliding apart.", barn_doors ), "progress", 50.0f, 0.0f, 100.0f, "How far the doors have opened, in percent" ), "vertical", 0.0f, 0.0f, 1.0f, "1 opens up and down instead of left and right" ), "feather", 1.0f, 0.0f, 2000.0f, "Soft edge in pixels" );
}