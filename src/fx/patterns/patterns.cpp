#include "fx/patterns/patterns.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::fractal_noise ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float size = base::most ( values [ 0 ] [ 0 ], 1.0f );
	int32_t detail = base::clamp ( static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), 1, 8 );
	float contrast = values [ 2 ] [ 0 ] / 100.0f;
	float depth = values [ 3 ] [ 0 ] / 360.0f + static_cast < float > ( when.time ) * values [ 4 ] [ 0 ];
	float amount = base::clamp ( values [ 5 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			if ( pixel [ 3 ] <= 0.0f )
				continue;

			float cloud = noise_layers ( ( static_cast < float > ( x ) + 0.5f ) / size, ( static_cast < float > ( y ) + 0.5f ) / size, depth, detail, 3u );
			float light = linear ( base::clamp ( ( cloud - 0.5f ) * contrast + 0.5f, 0.0f, 1.0f ) ) * pixel [ 3 ];

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::mix ( pixel [ c ], light, amount );
		}
	}
}

void fx::stripes ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float wide = base::most ( values [ 2 ] [ 0 ], 1.0f );
	float angle = values [ 3 ] [ 0 ] * base::pi / 180.0f;
	float ax = base::cosine ( angle );
	float ay = base::sine ( angle );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float along = ( ( static_cast < float > ( x ) + 0.5f ) * ax + ( static_cast < float > ( y ) + 0.5f ) * ay ) / wide;
			float inside = along - 2.0f * base::floor ( along * 0.5f );
			float edge = base::clamp ( ( base::absolute ( inside - 1.0f ) - 0.5f ) * wide + 0.5f, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::mix ( linear ( values [ 1 ] [ c ] ), linear ( values [ 0 ] [ c ] ), edge ) * pixel [ 3 ];
		}
	}
}

void fx::dots ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float space = base::most ( values [ 2 ] [ 0 ], 2.0f );
	float radius = space * base::clamp ( values [ 3 ] [ 0 ], 0.0f, 150.0f ) / 200.0f;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float dx = static_cast < float > ( x ) + 0.5f - ( base::floor ( ( static_cast < float > ( x ) + 0.5f ) / space ) + 0.5f ) * space;
			float dy = static_cast < float > ( y ) + 0.5f - ( base::floor ( ( static_cast < float > ( y ) + 0.5f ) / space ) + 0.5f ) * space;
			float cover = base::clamp ( radius - base::root ( dx * dx + dy * dy ) + 0.5f, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::mix ( linear ( values [ 1 ] [ c ] ), linear ( values [ 0 ] [ c ] ), cover ) * pixel [ 3 ];
		}
	}
}

void fx::cells ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float size = base::most ( values [ 2 ] [ 0 ], 2.0f );
	float depth = values [ 3 ] [ 0 ] / 360.0f + static_cast < float > ( when.time ) * values [ 4 ] [ 0 ];

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			if ( pixel [ 3 ] <= 0.0f )
				continue;

			float px = ( static_cast < float > ( x ) + 0.5f ) / size;
			float py = ( static_cast < float > ( y ) + 0.5f ) / size;
			int32_t cell_x = static_cast < int32_t > ( base::floor ( px ) );
			int32_t cell_y = static_cast < int32_t > ( base::floor ( py ) );
			float nearest = 4.0f;

			for ( int32_t v = -1; v <= 1; v++ )
				for ( int32_t h = -1; h <= 1; h++ ) {
					uint32_t at_x = static_cast < uint32_t > ( cell_x + h );
					uint32_t at_y = static_cast < uint32_t > ( cell_y + v );
					float turn = ( noise_at ( at_x, at_y, 29u ) + depth ) * 2.0f * base::pi;
					float reach = 0.15f + 0.3f * noise_at ( at_x, at_y, 71u );
					float dx = static_cast < float > ( cell_x + h ) + 0.5f + base::cosine ( turn ) * reach - px;
					float dy = static_cast < float > ( cell_y + v ) + 0.5f + base::sine ( turn ) * reach - py;

					nearest = base::least ( nearest, dx * dx + dy * dy );
				}

			float t = base::clamp ( base::root ( nearest ), 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::mix ( linear ( values [ 0 ] [ c ] ), linear ( values [ 1 ] [ c ] ), t ) * pixel [ 3 ];
		}
	}
}

void fx::circle ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float cx = static_cast < float > ( picture.width ) * values [ 1 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 1 ] [ 1 ] / 100.0f;
	float radius = values [ 2 ] [ 0 ];
	float soft = base::most ( values [ 3 ] [ 0 ], 1.0f );
	float amount = base::clamp ( values [ 4 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float cover = base::clamp ( ( radius - base::root ( dx * dx + dy * dy ) ) / soft + 0.5f, 0.0f, 1.0f ) * amount;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::mix ( pixel [ c ], linear ( values [ 0 ] [ c ] ) * pixel [ 3 ], cover );
		}
	}
}

void fx::four_color ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float across = ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( picture.width );
			float down = ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( picture.height );

			for ( int32_t c = 0; c < 3; c++ ) {
				float upper = base::mix ( linear ( values [ 0 ] [ c ] ), linear ( values [ 1 ] [ c ] ), across );
				float lower = base::mix ( linear ( values [ 2 ] [ c ] ), linear ( values [ 3 ] [ c ] ), across );

				pixel [ c ] = base::mix ( upper, lower, down ) * pixel [ 3 ];
			}
		}
	}
}

void fx::patterns_add ( ) {
	kind& noise = catalog_add ( "fractal_noise", "Fractal noise", "Generate", "Fills the layer's shape with soft, cloud-like noise that can drift over time.", fractal_noise );

	with_number ( noise, "size", 80.0f, 1.0f, 4000.0f, "Size of the largest clouds in pixels" );
	with_number ( noise, "detail", 5.0f, 1.0f, 8.0f, "Layers of finer noise added on top" );
	with_number ( noise, "contrast", 150.0f, 0.0f, 1000.0f, "Contrast in percent" );
	with_number ( noise, "evolution", 0.0f, -36000.0f, 36000.0f, "Shape of the noise, in degrees" );
	with_number ( noise, "speed", 0.0f, 0.0f, 20.0f, "How fast the noise drifts on its own" );
	with_number ( noise, "amount", 100.0f, 0.0f, 100.0f, "How much of the noise replaces the layer, in percent" );
	with_number ( with_number ( with_color ( with_color ( catalog_add ( "stripes", "Stripes", "Generate", "Fills the layer's shape with two-color stripes at any angle.", stripes ), "first", 0xE6C34A, "First stripe color" ), "second", 0x14181D, "Second stripe color" ), "width", 24.0f, 1.0f, 4000.0f, "Stripe width in pixels" ), "angle", 45.0f, -3600.0f, 3600.0f, "Direction in degrees" );
	with_number ( with_number ( with_color ( with_color ( catalog_add ( "dots", "Dots", "Generate", "Fills the layer's shape with a regular pattern of round dots.", dots ), "color", 0xE6C34A, "Dot color" ), "background", 0x14181D, "Color between the dots" ), "spacing", 24.0f, 2.0f, 4000.0f, "Distance between dot centers in pixels" ), "size", 50.0f, 0.0f, 150.0f, "Dot size in percent of the spacing" );
	with_number ( with_number ( with_number ( with_color ( with_color ( catalog_add ( "cells", "Cells", "Generate", "Fills the layer's shape with an organic cell pattern that can move over time.", cells ), "inner", 0x14181D, "Color at the cell centers" ), "outer", 0xE6C34A, "Color at the cell edges" ), "size", 48.0f, 2.0f, 4000.0f, "Cell size in pixels" ), "evolution", 0.0f, -36000.0f, 36000.0f, "Shape of the pattern, in degrees" ), "speed", 0.0f, 0.0f, 20.0f, "How fast the cells move on their own" );
	with_number ( with_number ( with_number ( with_point ( with_color ( catalog_add ( "circle", "Circle", "Generate", "Draws a filled circle over the layer, with a soft or hard edge.", circle ), "color", 0xE6C34A, "Circle color" ), "center", 50.0f, 50.0f, "Center, in percent of width and height" ), "radius", 120.0f, 0.0f, 20000.0f, "Radius in pixels" ), "feather", 1.0f, 0.0f, 4000.0f, "Edge softness in pixels" ), "amount", 100.0f, 0.0f, 100.0f, "Opacity in percent" );
	with_color ( with_color ( with_color ( with_color ( catalog_add ( "four_color", "Four-color gradient", "Generate", "Fills the layer's shape with a blend of four corner colors.", four_color ), "top_left", 0xE6C34A, "Color at the top left" ), "top_right", 0xE5484D, "Color at the top right" ), "bottom_left", 0x3E7BD6, "Color at the bottom left" ), "bottom_right", 0x14181D, "Color at the bottom right" );
}