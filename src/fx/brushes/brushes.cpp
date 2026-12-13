#include "fx/brushes/brushes.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::compound_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t source = static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f );
	float most = values [ 1 ] [ 0 ];
	bool flip = values [ 2 ] [ 0 ] > 0.5f;
	draw::canvas map;
	draw::canvas levels [ 5 ];

	if ( most < 0.25f || source < 1 || !when.fetch_layer || !when.fetch_layer ( when.from, source, when.time, map ) || map.width != picture.width || map.height != picture.height )
		return;

	for ( int32_t k = 0; k < 5; k++ ) {
		copy_canvas ( picture, levels [ k ] );

		if ( k > 0 )
			blur_canvas ( levels [ k ], most * static_cast < float > ( k ) / 4.0f, most * static_cast < float > ( k ) / 4.0f );
	}

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float rgb [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float amount = color_get ( map.rgba.data ( ) + i * 4, rgb ) ? encoded ( base::clamp ( luma_of ( rgb ), 0.0f, 1.0f ) ) * map.rgba [ i * 4 + 3 ] : 0.0f;

		if ( flip )
			amount = 1.0f - amount;

		float step = amount * 4.0f;
		int32_t low = base::clamp ( static_cast < int32_t > ( step ), 0, 3 );
		float t = step - static_cast < float > ( low );

		for ( int32_t c = 0; c < 4; c++ )
			picture.rgba [ i * 4 + c ] = base::mix ( levels [ low ].rgba [ i * 4 + c ], levels [ low + 1 ].rgba [ i * 4 + c ], t );
	}
}

void fx::smart_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t radius = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 1, 16 );
	float limit = values [ 1 ] [ 0 ] / 100.0f;
	draw::canvas original;

	copy_canvas ( picture, original );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			const float* here = original.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float sum [ 4 ] = { };
			float weight = 0.0f;

			for ( int32_t dy = -radius; dy <= radius; dy++ ) {
				for ( int32_t dx = -radius; dx <= radius; dx++ ) {
					int32_t sx = base::clamp ( x + dx, 0, picture.width - 1 );
					int32_t sy = base::clamp ( y + dy, 0, picture.height - 1 );
					const float* other = original.rgba.data ( ) + ( sy * picture.width + sx ) * 4;
					float gap = base::absolute ( other [ 0 ] - here [ 0 ] ) + base::absolute ( other [ 1 ] - here [ 1 ] ) + base::absolute ( other [ 2 ] - here [ 2 ] ) + base::absolute ( other [ 3 ] - here [ 3 ] );

					if ( gap > limit )
						continue;

					for ( int32_t c = 0; c < 4; c++ )
						sum [ c ] += other [ c ];

					weight += 1.0f;
				}
			}

			for ( int32_t c = 0; c < 4; c++ )
				picture.rgba [ ( y * picture.width + x ) * 4 + c ] = sum [ c ] / base::most ( weight, 1.0f );
		}
	}
}

void fx::color_emboss ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float angle = values [ 0 ] [ 0 ] * base::pi / 180.0f;
	float relief = values [ 1 ] [ 0 ];
	float contrast = values [ 2 ] [ 0 ] / 100.0f;
	float dx = base::cosine ( angle ) * relief;
	float dy = -base::sine ( angle ) * relief;
	draw::canvas original;

	copy_canvas ( picture, original );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float ahead [ 4 ];
			float behind [ 4 ];
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			draw::canvas_sample ( original, static_cast < float > ( x ) + 0.5f + dx, static_cast < float > ( y ) + 0.5f + dy, ahead );
			draw::canvas_sample ( original, static_cast < float > ( x ) + 0.5f - dx, static_cast < float > ( y ) + 0.5f - dy, behind );

			float lift = ( ( ahead [ 0 ] + ahead [ 1 ] + ahead [ 2 ] ) - ( behind [ 0 ] + behind [ 1 ] + behind [ 2 ] ) ) / 3.0f * contrast;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::clamp ( pixel [ c ] + lift * pixel [ 3 ], 0.0f, pixel [ 3 ] );
		}
	}
}

void fx::brush_strokes ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float angle = values [ 0 ] [ 0 ] * base::pi / 180.0f;
	float length = base::most ( values [ 1 ] [ 0 ], 1.0f );
	float wander = values [ 2 ] [ 0 ] / 100.0f;
	float size = base::most ( values [ 3 ] [ 0 ], 2.0f );
	uint32_t seed = static_cast < uint32_t > ( values [ 4 ] [ 0 ] ) * 7919u + 3u;
	int32_t steps = base::clamp ( static_cast < int32_t > ( length ), 2, 48 );
	draw::canvas original;

	copy_canvas ( picture, original );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float turn = angle + ( noise_smooth ( static_cast < float > ( x ) / size, static_cast < float > ( y ) / size, 0.0f, seed ) - 0.5f ) * 2.0f * base::pi * wander;
			float ax = base::cosine ( turn );
			float ay = -base::sine ( turn );
			float sum [ 4 ] = { };

			for ( int32_t s = 0; s < steps; s++ ) {
				float along = ( static_cast < float > ( s ) / static_cast < float > ( steps - 1 ) - 0.5f ) * length;
				float found [ 4 ];

				draw::canvas_sample ( original, static_cast < float > ( x ) + 0.5f + ax * along, static_cast < float > ( y ) + 0.5f + ay * along, found );

				for ( int32_t c = 0; c < 4; c++ )
					sum [ c ] += found [ c ];
			}

			for ( int32_t c = 0; c < 4; c++ )
				picture.rgba [ ( y * picture.width + x ) * 4 + c ] = sum [ c ] / static_cast < float > ( steps );
		}
	}
}

void fx::motion_tile ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float tile_x = base::clamp ( values [ 0 ] [ 0 ], 1.0f, 100.0f ) / 100.0f * static_cast < float > ( picture.width );
	float tile_y = base::clamp ( values [ 1 ] [ 0 ], 1.0f, 100.0f ) / 100.0f * static_cast < float > ( picture.height );
	bool mirror = values [ 2 ] [ 0 ] > 0.5f;
	float shift = values [ 3 ] [ 0 ] / 100.0f;
	float cx = static_cast < float > ( picture.width ) * 0.5f;
	float cy = static_cast < float > ( picture.height ) * 0.5f;
	draw::canvas original;

	copy_canvas ( picture, original );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float u = ( static_cast < float > ( x ) + 0.5f - cx ) / tile_x + 0.5f;
			float v = ( static_cast < float > ( y ) + 0.5f - cy ) / tile_y + 0.5f;
			float row = base::floor ( v );

			u += shift * row;

			float column = base::floor ( u );
			float fu = u - column;
			float fv = v - row;

			if ( mirror && static_cast < int32_t > ( column ) % 2 != 0 )
				fu = 1.0f - fu;

			if ( mirror && static_cast < int32_t > ( row ) % 2 != 0 )
				fv = 1.0f - fv;

			draw::canvas_sample ( original, cx + ( fu - 0.5f ) * tile_x, cy + ( fv - 0.5f ) * tile_y, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::brushes_add ( ) {
	kind& compound = catalog_add ( "compound_blur", "Compound blur", "Blur", "Blurs the layer more where another layer is brighter, for depth-of-field and heat-haze looks driven by a map.", compound_blur );

	with_number ( compound, "blur_layer", 0.0f, 0.0f, 1000000.0f, "Id of the layer whose brightness sets the blur, as layer_list reports it" );
	with_number ( compound, "maximum", 20.0f, 0.0f, 500.0f, "Blur where the map is white, in pixels" );
	with_number ( compound, "invert", 0.0f, 0.0f, 1.0f, "1 blurs more where the map is dark" );

	kind& smart = catalog_add ( "smart_blur", "Smart blur", "Blur", "Smooths areas of similar color while keeping the edges between them sharp.", smart_blur );

	with_number ( smart, "radius", 4.0f, 1.0f, 16.0f, "How far to look for similar pixels" );
	with_number ( smart, "threshold", 15.0f, 0.0f, 400.0f, "How different a pixel may be and still be blended, in percent" );

	kind& relief = catalog_add ( "color_emboss", "Color emboss", "Stylize", "Raises the picture's edges like an emboss while keeping its colors.", color_emboss );

	with_number ( relief, "direction", 135.0f, -360.0f, 360.0f, "Direction of the light in degrees" );
	with_number ( relief, "relief", 2.0f, 0.5f, 20.0f, "Height of the relief in pixels" );
	with_number ( relief, "contrast", 150.0f, 0.0f, 1000.0f, "Strength in percent" );

	kind& painterly = catalog_add ( "brush_strokes", "Brush strokes", "Stylize", "Smears the picture along short strokes that wander in direction, like a painting.", brush_strokes );

	with_number ( painterly, "angle", 135.0f, -360.0f, 360.0f, "Main stroke direction in degrees" );
	with_number ( painterly, "length", 12.0f, 1.0f, 48.0f, "Stroke length in pixels" );
	with_number ( painterly, "randomness", 30.0f, 0.0f, 100.0f, "How much the direction wanders, in percent" );
	with_number ( painterly, "patch", 24.0f, 2.0f, 400.0f, "Size of the areas that share a direction, in pixels" );
	with_number ( painterly, "seed", 1.0f, 0.0f, 10000.0f, "Picks different strokes" );

	kind& tiles = catalog_add ( "motion_tile", "Motion tile", "Stylize", "Repeats the picture as tiles around itself, optionally mirrored and offset by row, to fill the frame.", motion_tile );

	with_number ( tiles, "tile_width", 50.0f, 1.0f, 100.0f, "Width of one tile in percent of the frame" );
	with_number ( tiles, "tile_height", 50.0f, 1.0f, 100.0f, "Height of one tile in percent of the frame" );
	with_number ( tiles, "mirror", 0.0f, 0.0f, 1.0f, "1 mirrors every other tile so the edges meet" );
	with_number ( tiles, "phase", 0.0f, -100.0f, 100.0f, "How far each row is shifted, in percent of a tile" );
}