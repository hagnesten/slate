#include "fx/distort/distort.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::offset ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	int32_t shift_x = static_cast < int32_t > ( base::round ( values [ 0 ] [ 0 ] ) );
	int32_t shift_y = static_cast < int32_t > ( base::round ( values [ 0 ] [ 1 ] ) );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			int32_t from_x = ( ( x - shift_x ) % picture.width + picture.width ) % picture.width;
			int32_t from_y = ( ( y - shift_y ) % picture.height + picture.height ) % picture.height;

			for ( int32_t c = 0; c < 4; c++ )
				picture.rgba [ ( y * picture.width + x ) * 4 + c ] = source.rgba [ ( from_y * picture.width + from_x ) * 4 + c ];
		}
	}
}

void fx::flip ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	bool across = values [ 0 ] [ 0 ] >= 0.5f;
	bool down = values [ 1 ] [ 0 ] >= 0.5f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			int32_t from_x = across ? picture.width - 1 - x : x;
			int32_t from_y = down ? picture.height - 1 - y : y;

			for ( int32_t c = 0; c < 4; c++ )
				picture.rgba [ ( y * picture.width + x ) * 4 + c ] = source.rgba [ ( from_y * picture.width + from_x ) * 4 + c ];
		}
	}
}

void fx::mirror ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t middle = static_cast < int32_t > ( static_cast < float > ( picture.width ) * base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = middle; x < picture.width; x++ ) {
			int32_t from_x = middle - 1 - ( x - middle );

			for ( int32_t c = 0; c < 4; c++ )
				picture.rgba [ ( y * picture.width + x ) * 4 + c ] = from_x >= 0 ? picture.rgba [ ( y * picture.width + from_x ) * 4 + c ] : 0.0f;
		}
	}
}

void fx::wave ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float tall = values [ 0 ] [ 0 ];
	float length = base::most ( values [ 1 ] [ 0 ], 1.0f );
	float phase = values [ 2 ] [ 0 ] * base::pi / 180.0f + static_cast < float > ( when.time ) * values [ 3 ] [ 0 ] * 2.0f * base::pi;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float turn = ( static_cast < float > ( x ) / length ) * 2.0f * base::pi + phase;
			float wrapped = turn - 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );

			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f + base::sine ( wrapped ) * tall, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::bulge ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float cx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float reach = base::most ( values [ 1 ] [ 0 ], 1.0f );
	float amount = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, -1.0f, 1.0f );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float far = base::root ( dx * dx + dy * dy ) / reach;

			if ( far >= 1.0f )
				continue;

			float pull = 1.0f - amount * ( 1.0f - far ) * ( 1.0f - far );

			draw::canvas_sample ( source, cx + dx * pull, cy + dy * pull, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::twirl ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float cx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float reach = base::most ( values [ 1 ] [ 0 ], 1.0f );
	float most = values [ 2 ] [ 0 ] * base::pi / 180.0f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float far = base::root ( dx * dx + dy * dy ) / reach;

			if ( far >= 1.0f )
				continue;

			float turn = most * ( 1.0f - far ) * ( 1.0f - far );
			float wrapped = turn - 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );
			float c = base::cosine ( wrapped );
			float s = base::sine ( wrapped );

			draw::canvas_sample ( source, cx + dx * c + dy * s, cy - dx * s + dy * c, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::ripple ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float cx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float tall = values [ 1 ] [ 0 ];
	float length = base::most ( values [ 2 ] [ 0 ], 1.0f );
	float phase = static_cast < float > ( when.time ) * values [ 3 ] [ 0 ] * 2.0f * base::pi;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float far = base::root ( dx * dx + dy * dy );
			float turn = far / length * 2.0f * base::pi - phase;
			float wrapped = turn - 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );
			float push = far > 0.001f ? base::sine ( wrapped ) * tall / far : 0.0f;

			draw::canvas_sample ( source, cx + dx * ( 1.0f + push ), cy + dy * ( 1.0f + push ), picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::distort_add ( ) {
	with_point ( catalog_add ( "offset", "Offset", "Distort", "Slides the picture and wraps what leaves one edge back in at the other.", offset ), "shift", 0.0f, 0.0f, "Pixels to move right and down" );
	with_number ( with_number ( catalog_add ( "flip", "Flip", "Distort", "Flips the picture left to right, top to bottom, or both.", flip ), "horizontal", 1.0f, 0.0f, 1.0f, "1 flips left to right" ), "vertical", 0.0f, 0.0f, 1.0f, "1 flips top to bottom" );
	with_number ( catalog_add ( "mirror", "Mirror", "Distort", "Reflects the left part of the picture onto the right.", mirror ), "center", 50.0f, 0.0f, 100.0f, "Where the mirror stands, in percent of the width" );
	with_number ( with_number ( with_number ( with_number ( catalog_add ( "wave", "Wave", "Distort", "Bends the picture into a moving sine wave.", wave ), "height", 10.0f, 0.0f, 1000.0f, "Wave height in pixels" ), "length", 120.0f, 1.0f, 10000.0f, "Distance between crests in pixels" ), "phase", 0.0f, -3600.0f, 3600.0f, "Starting phase in degrees" ), "speed", 1.0f, -20.0f, 20.0f, "Cycles per second" );
	with_number ( with_number ( with_point ( catalog_add ( "bulge", "Bulge", "Distort", "Swells or pinches the picture around a point.", bulge ), "center", 50.0f, 50.0f, "Center, in percent of width and height" ), "radius", 300.0f, 1.0f, 10000.0f, "Reach in pixels" ), "amount", 50.0f, -100.0f, 100.0f, "Positive swells, negative pinches" );
	with_number ( with_number ( with_point ( catalog_add ( "twirl", "Twirl", "Distort", "Spins the picture around a point, most at the center.", twirl ), "center", 50.0f, 50.0f, "Center, in percent of width and height" ), "radius", 300.0f, 1.0f, 10000.0f, "Reach in pixels" ), "angle", 90.0f, -3600.0f, 3600.0f, "Turn at the center, in degrees" );
	with_number ( with_number ( with_number ( with_point ( catalog_add ( "ripple", "Ripple", "Distort", "Sends rings outward from a point, like a drop in water.", ripple ), "center", 50.0f, 50.0f, "Center, in percent of width and height" ), "height", 8.0f, 0.0f, 500.0f, "Ring height in pixels" ), "length", 80.0f, 1.0f, 10000.0f, "Distance between rings in pixels" ), "speed", 1.0f, -20.0f, 20.0f, "Rings per second" );
}