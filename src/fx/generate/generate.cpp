#include "fx/generate/generate.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::gradient ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float angle = values [ 2 ] [ 0 ] * base::pi / 180.0f;
	float ax = base::cosine ( angle );
	float ay = base::sine ( angle );
	float half_w = static_cast < float > ( picture.width ) * 0.5f;
	float half_h = static_cast < float > ( picture.height ) * 0.5f;
	float span = base::absolute ( ax ) * half_w + base::absolute ( ay ) * half_h;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float along = ( ( static_cast < float > ( x ) + 0.5f - half_w ) * ax + ( static_cast < float > ( y ) + 0.5f - half_h ) * ay ) / base::most ( span, 0.001f );
			float t = base::clamp ( along * 0.5f + 0.5f, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::mix ( linear ( values [ 0 ] [ c ] ), linear ( values [ 1 ] [ c ] ), t ) * pixel [ 3 ];
		}
	}
}

void fx::radial_gradient ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float cx = static_cast < float > ( picture.width ) * values [ 2 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 2 ] [ 1 ] / 100.0f;
	float reach = base::most ( values [ 3 ] [ 0 ], 1.0f );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float t = base::clamp ( base::root ( dx * dx + dy * dy ) / reach, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::mix ( linear ( values [ 0 ] [ c ] ), linear ( values [ 1 ] [ c ] ), t ) * pixel [ 3 ];
		}
	}
}

void fx::checkerboard ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t cell = base::clamp ( static_cast < int32_t > ( values [ 2 ] [ 0 ] + 0.5f ), 1, 8192 );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			const float* tone = ( x / cell + y / cell ) % 2 == 0 ? values [ 0 ] : values [ 1 ];

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = linear ( tone [ c ] ) * pixel [ 3 ];
		}
	}
}

void fx::grid ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t cell = base::clamp ( static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), 2, 8192 );
	int32_t line = base::clamp ( static_cast < int32_t > ( values [ 2 ] [ 0 ] + 0.5f ), 1, cell );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			if ( x % cell >= line && y % cell >= line )
				continue;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = linear ( values [ 0 ] [ c ] ) * pixel [ 3 ];
		}
	}
}

void fx::generate_add ( ) {
	with_number ( with_color ( with_color ( catalog_add ( "gradient", "Gradient", "Generate", "Fills the layer's shape with a straight blend between two colors.", gradient ), "start", 0x14181D, "Color at the start" ), "end", 0xE6C34A, "Color at the end" ), "angle", 90.0f, -3600.0f, 3600.0f, "Direction in degrees; 90 runs top to bottom" );
	with_number ( with_point ( with_color ( with_color ( catalog_add ( "radial_gradient", "Radial gradient", "Generate", "Fills the layer's shape with a round blend from a center color to an outer color.", radial_gradient ), "inner", 0xE6C34A, "Color at the center" ), "outer", 0x14181D, "Color at the edge" ), "center", 50.0f, 50.0f, "Center, in percent of width and height" ), "radius", 600.0f, 1.0f, 20000.0f, "Reach in pixels" );
	with_number ( with_color ( with_color ( catalog_add ( "checkerboard", "Checkerboard", "Generate", "Fills the layer's shape with a two-color checker pattern.", checkerboard ), "first", 0x2C3136, "First square color" ), "second", 0x6B737C, "Second square color" ), "size", 64.0f, 1.0f, 8192.0f, "Square size in pixels" );
	with_number ( with_number ( with_color ( catalog_add ( "grid", "Grid", "Generate", "Draws grid lines over the layer.", grid ), "color", 0xFFFFFF, "Line color" ), "size", 64.0f, 2.0f, 8192.0f, "Distance between lines in pixels" ), "width", 2.0f, 1.0f, 512.0f, "Line thickness in pixels" );
}