#include "fx/warps/warps.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::polar ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	bool wrap = values [ 0 ] [ 0 ] >= 0.5f;
	float wide = static_cast < float > ( picture.width );
	float tall = static_cast < float > ( picture.height );
	float reach = base::least ( wide, tall ) * 0.5f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;

			if ( wrap ) {
				float dx = px - wide * 0.5f;
				float dy = py - tall * 0.5f;
				float turn = base::angle_of ( dx, -dy ) / ( 2.0f * base::pi );

				draw::canvas_sample ( source, ( turn < 0.0f ? turn + 1.0f : turn ) * wide, base::root ( dx * dx + dy * dy ) / reach * tall, pixel );
			} else {
				float angle = px / wide * 2.0f * base::pi;
				float far = py / tall * reach;

				draw::canvas_sample ( source, wide * 0.5f + base::sine ( angle ) * far, tall * 0.5f - base::cosine ( angle ) * far, pixel );
			}
		}
	}
}

void fx::kaleidoscope ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float cx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float wedge = 2.0f * base::pi / base::clamp ( base::round ( values [ 1 ] [ 0 ] ), 2.0f, 64.0f );
	float spin = values [ 2 ] [ 0 ] * base::pi / 180.0f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float far = base::root ( dx * dx + dy * dy );
			float angle = base::angle_of ( dy, dx ) - spin;

			angle -= wedge * base::floor ( angle / wedge );

			if ( angle > wedge * 0.5f )
				angle = wedge - angle;

			draw::canvas_sample ( source, cx + base::cosine ( angle + spin ) * far, cy + base::sine ( angle + spin ) * far, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::tile ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float columns = base::clamp ( base::round ( values [ 0 ] [ 0 ] ), 1.0f, 64.0f );
	float rows = base::clamp ( base::round ( values [ 1 ] [ 0 ] ), 1.0f, 64.0f );
	bool mirrored = values [ 2 ] [ 0 ] >= 0.5f;
	float wide = static_cast < float > ( picture.width );
	float tall = static_cast < float > ( picture.height );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float across = ( static_cast < float > ( x ) + 0.5f ) / wide * columns;
			float down = ( static_cast < float > ( y ) + 0.5f ) / tall * rows;
			int32_t column = static_cast < int32_t > ( across );
			int32_t row = static_cast < int32_t > ( down );

			across -= static_cast < float > ( column );
			down -= static_cast < float > ( row );

			if ( mirrored && column % 2 == 1 )
				across = 1.0f - across;

			if ( mirrored && row % 2 == 1 )
				down = 1.0f - down;

			draw::canvas_sample ( source, across * wide, down * tall, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::lens_distortion ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float bend = values [ 0 ] [ 0 ] / 100.0f * 0.5f;
	float cx = static_cast < float > ( picture.width ) * 0.5f;
	float cy = static_cast < float > ( picture.height ) * 0.5f;
	float reach = base::root ( cx * cx + cy * cy );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = ( static_cast < float > ( x ) + 0.5f - cx ) / reach;
			float dy = ( static_cast < float > ( y ) + 0.5f - cy ) / reach;
			float scale = 1.0f + bend * ( dx * dx + dy * dy );

			draw::canvas_sample ( source, cx + dx * scale * reach, cy + dy * scale * reach, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::split_sample ( const draw::canvas& source, float x, float y, float shift_x, float shift_y, float* out ) {
	float first [ 4 ];
	float middle [ 4 ];
	float last [ 4 ];

	draw::canvas_sample ( source, x + shift_x, y + shift_y, first );
	draw::canvas_sample ( source, x, y, middle );
	draw::canvas_sample ( source, x - shift_x, y - shift_y, last );
	out [ 0 ] = first [ 0 ];
	out [ 1 ] = middle [ 1 ];
	out [ 2 ] = last [ 2 ];
	out [ 3 ] = base::most ( middle [ 3 ], base::most ( first [ 3 ], last [ 3 ] ) );
}

void fx::chromatic_aberration ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float amount = values [ 0 ] [ 0 ];
	float cx = static_cast < float > ( picture.width ) * 0.5f;
	float cy = static_cast < float > ( picture.height ) * 0.5f;
	float reach = base::root ( cx * cx + cy * cy );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;

			split_sample ( source, px, py, ( px - cx ) / reach * amount, ( py - cy ) / reach * amount, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::rgb_split ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float angle = values [ 1 ] [ 0 ] * base::pi / 180.0f;
	float shift_x = base::cosine ( angle ) * values [ 0 ] [ 0 ];
	float shift_y = base::sine ( angle ) * values [ 0 ] [ 0 ];

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ )
		for ( int32_t x = 0; x < picture.width; x++ )
			split_sample ( source, static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, shift_x, shift_y, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
}

void fx::glitch ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float amount = values [ 0 ] [ 0 ];
	int32_t bands = base::clamp ( static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), 1, 512 );
	uint32_t tick = static_cast < uint32_t > ( static_cast < int32_t > ( base::floor ( static_cast < float > ( when.time ) * values [ 2 ] [ 0 ] ) ) );
	uint32_t seed = static_cast < uint32_t > ( static_cast < int32_t > ( values [ 3 ] [ 0 ] ) );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		uint32_t band = static_cast < uint32_t > ( y * bands / base::most ( picture.height, 1 ) );
		bool torn = noise_at ( band, tick, seed + 17u ) > 0.55f;
		float shift = torn ? ( noise_at ( band, tick, seed ) - 0.5f ) * 2.0f * amount : 0.0f;
		float split = torn ? shift * 0.25f : 0.0f;

		for ( int32_t x = 0; x < picture.width; x++ )
			split_sample ( source, static_cast < float > ( x ) + 0.5f - shift, static_cast < float > ( y ) + 0.5f, split, 0.0f, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
	}
}

void fx::turbulent_displace ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float amount = values [ 0 ] [ 0 ];
	float size = base::most ( values [ 1 ] [ 0 ], 1.0f );
	float depth = values [ 2 ] [ 0 ] / 360.0f + static_cast < float > ( when.time ) * values [ 3 ] [ 0 ];

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float push_x = ( noise_layers ( px / size, py / size, depth, 3, 5u ) - 0.5f ) * 2.0f * amount;
			float push_y = ( noise_layers ( px / size, py / size, depth, 3, 911u ) - 0.5f ) * 2.0f * amount;

			draw::canvas_sample ( source, px + push_x, py + push_y, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::transform ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float cx = static_cast < float > ( picture.width ) * 0.5f;
	float cy = static_cast < float > ( picture.height ) * 0.5f;
	float to_x = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float to_y = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float scale = base::most ( base::absolute ( values [ 1 ] [ 0 ] ) / 100.0f, 0.0001f );
	float angle = -values [ 2 ] [ 0 ] * base::pi / 180.0f;
	float turn_x = base::cosine ( angle );
	float turn_y = base::sine ( angle );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = ( static_cast < float > ( x ) + 0.5f - to_x ) / scale;
			float dy = ( static_cast < float > ( y ) + 0.5f - to_y ) / scale;

			draw::canvas_sample ( source, cx + dx * turn_x - dy * turn_y, cy + dx * turn_y + dy * turn_x, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::warps_add ( ) {
	with_number ( catalog_add ( "polar", "Polar coordinates", "Distort", "Wraps the picture around its center, or unwraps a round picture into a strip.", polar ), "to_polar", 1.0f, 0.0f, 1.0f, "1 wraps the picture into a circle, 0 unwraps it" );
	with_number ( with_number ( with_point ( catalog_add ( "kaleidoscope", "Kaleidoscope", "Distort", "Mirrors one wedge of the picture around a center, like a kaleidoscope.", kaleidoscope ), "center", 50.0f, 50.0f, "Center, in percent of width and height" ), "segments", 6.0f, 2.0f, 64.0f, "Number of mirrored wedges" ), "angle", 0.0f, -3600.0f, 3600.0f, "Rotation of the pattern in degrees" );
	with_number ( with_number ( with_number ( catalog_add ( "tile", "Tile", "Distort", "Repeats the picture in rows and columns.", tile ), "columns", 2.0f, 1.0f, 64.0f, "Copies across" ), "rows", 2.0f, 1.0f, 64.0f, "Copies down" ), "mirror", 0.0f, 0.0f, 1.0f, "1 flips every other copy so the edges meet" );
	with_number ( catalog_add ( "lens_distortion", "Lens distortion", "Distort", "Bends the picture like a wide or long lens: barrel or pincushion.", lens_distortion ), "amount", 30.0f, -100.0f, 100.0f, "Positive bulges outward, negative pinches inward" );
	with_number ( catalog_add ( "chromatic_aberration", "Chromatic aberration", "Distort", "Pulls red and blue apart toward the edges, like a cheap lens.", chromatic_aberration ), "amount", 6.0f, 0.0f, 200.0f, "Separation at the corners in pixels" );
	with_number ( with_number ( catalog_add ( "rgb_split", "RGB split", "Distort", "Slides the red and blue channels apart in one direction.", rgb_split ), "distance", 8.0f, 0.0f, 500.0f, "How far the channels move in pixels" ), "angle", 0.0f, -3600.0f, 3600.0f, "Direction in degrees" );
	with_number ( with_number ( with_number ( with_number ( catalog_add ( "glitch", "Glitch", "Distort", "Tears the picture into bands that jump sideways and split color, changing over time.", glitch ), "amount", 40.0f, 0.0f, 2000.0f, "Largest jump in pixels" ), "bands", 14.0f, 1.0f, 512.0f, "Number of horizontal bands" ), "speed", 8.0f, 0.0f, 120.0f, "Changes per second" ), "seed", 1.0f, 0.0f, 100000.0f, "Picks a different random pattern" );
	with_number ( with_number ( with_number ( with_number ( catalog_add ( "turbulent_displace", "Turbulent displace", "Distort", "Pushes pixels around with soft, cloud-like noise that can drift over time.", turbulent_displace ), "amount", 20.0f, 0.0f, 2000.0f, "Largest push in pixels" ), "size", 60.0f, 1.0f, 4000.0f, "Size of the swirls in pixels" ), "evolution", 0.0f, -36000.0f, 36000.0f, "Shape of the noise, in degrees" ), "speed", 0.0f, 0.0f, 20.0f, "How fast the noise drifts on its own" );
	with_number ( with_number ( with_point ( catalog_add ( "transform", "Transform", "Distort", "Moves, scales and rotates the picture inside the layer, after other effects.", transform ), "position", 50.0f, 50.0f, "Where the center goes, in percent of width and height" ), "scale", 100.0f, 1.0f, 10000.0f, "Size in percent" ), "rotation", 0.0f, -36000.0f, 36000.0f, "Rotation in degrees" );
}