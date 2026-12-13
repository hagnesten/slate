#include "fx/keying/keying.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::screen_key ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	const float* screen = values [ 0 ];
	int32_t lead = screen [ 1 ] >= screen [ 0 ] && screen [ 1 ] >= screen [ 2 ] ? 1 : screen [ 2 ] >= screen [ 0 ] ? 2 : 0;
	int32_t first = lead == 0 ? 1 : 0;
	int32_t second = lead == 2 ? 1 : 2;
	float gain = values [ 1 ] [ 0 ] / 100.0f;
	float balance = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float black = values [ 3 ] [ 0 ] / 100.0f;
	float white = base::most ( values [ 4 ] [ 0 ] / 100.0f, black + 0.001f );
	float clean = base::clamp ( values [ 5 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float full = base::most ( screen [ lead ] - ( screen [ first ] * balance + screen [ second ] * ( 1.0f - balance ) ), 0.02f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float others = rgb [ first ] * balance + rgb [ second ] * ( 1.0f - balance );
		float solid = base::clamp ( ( 1.0f - base::most ( rgb [ lead ] - others, 0.0f ) / full * gain - black ) / ( white - black ), 0.0f, 1.0f );

		rgb [ lead ] = base::mix ( rgb [ lead ], base::least ( rgb [ lead ], others ), clean );
		pixel [ 3 ] *= solid;
		color_put ( pixel, rgb );
	}
}

void fx::soften_matte ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas soft;
	float radius = values [ 0 ] [ 0 ];

	if ( radius < 0.25f )
		return;

	copy_canvas ( picture, soft );
	blur_canvas ( soft, radius, radius );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		const float* blurred = soft.rgba.data ( ) + i * 4;
		const float* color = pixel [ 3 ] > 0.001f ? pixel : blurred;
		float had = color [ 3 ];
		float cover = base::clamp ( blurred [ 3 ], 0.0f, 1.0f );

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = had > 0.0001f ? base::clamp ( color [ c ] / had, 0.0f, 1.0f ) * cover : 0.0f;

		pixel [ 3 ] = cover;
	}
}

void fx::edge_tint ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas soft;
	float amount = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float tint [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	color_put ( tint, values [ 0 ] );
	copy_canvas ( picture, soft );
	blur_canvas ( soft, base::most ( values [ 1 ] [ 0 ], 0.5f ), base::most ( values [ 1 ] [ 0 ], 0.5f ) );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rim = base::clamp ( ( pixel [ 3 ] - soft.rgba [ i * 4 + 3 ] ) * 2.5f, 0.0f, 1.0f ) * amount;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = pixel [ c ] * ( 1.0f - rim ) + tint [ c ] * pixel [ 3 ] * rim;
	}
}

void fx::refine_box ( base::list < float >& values, int32_t width, int32_t height, int32_t radius ) {
	base::list < double > sums;
	int32_t stride = width + 1;

	sums.resize ( stride * ( height + 1 ) );

	for ( int32_t i = 0; i < sums.count ( ); i++ )
		sums [ i ] = 0.0;

	for ( int32_t y = 0; y < height; y++ )
		for ( int32_t x = 0; x < width; x++ )
			sums [ ( y + 1 ) * stride + x + 1 ] = static_cast < double > ( values [ y * width + x ] ) + sums [ y * stride + x + 1 ] + sums [ ( y + 1 ) * stride + x ] - sums [ y * stride + x ];

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			int32_t left = base::most ( x - radius, 0 );
			int32_t right = base::least ( x + radius + 1, width );
			int32_t top = base::most ( y - radius, 0 );
			int32_t bottom = base::least ( y + radius + 1, height );
			double total = sums [ bottom * stride + right ] - sums [ top * stride + right ] - sums [ bottom * stride + left ] + sums [ top * stride + left ];

			values [ y * width + x ] = static_cast < float > ( total / static_cast < double > ( ( right - left ) * ( bottom - top ) ) );
		}
	}
}

void fx::refine_matte ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t radius = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 1, 200 );
	float smooth = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float choke = values [ 2 ] [ 0 ] / 100.0f;
	int32_t width = picture.width;
	int32_t height = picture.height;
	int32_t pixels = width * height;
	base::list < float > colors;
	base::list < float > sums [ 9 ];
	base::list < float > alpha;

	colors.resize ( pixels * 3 );
	alpha.resize ( pixels );

	for ( int32_t k = 0; k < 9; k++ )
		sums [ k ].resize ( pixels );

	for ( int32_t i = 0; i < pixels; i++ ) {
		const float* pixel = picture.rgba.data ( ) + i * 4;
		float inside = pixel [ 3 ] > 0.9f ? 1.0f : 0.0f;
		float outside = pixel [ 3 ] < 0.1f ? 1.0f : 0.0f;

		for ( int32_t c = 0; c < 3; c++ )
			colors [ i * 3 + c ] = pixel [ 3 ] > 0.0001f ? encoded ( base::clamp ( pixel [ c ] / pixel [ 3 ], 0.0f, 1.0f ) ) : 0.0f;

		sums [ 0 ] [ i ] = inside;
		sums [ 1 ] [ i ] = outside;
		sums [ 8 ] [ i ] = pixel [ 3 ];

		for ( int32_t c = 0; c < 3; c++ ) {
			sums [ 2 + c ] [ i ] = inside * colors [ i * 3 + c ];
			sums [ 5 + c ] [ i ] = outside * colors [ i * 3 + c ];
		}

		alpha [ i ] = pixel [ 3 ];
	}

	for ( int32_t k = 0; k < 9; k++ )
		refine_box ( sums [ k ], width, height, radius );

	for ( int32_t i = 0; i < pixels; i++ ) {
		float near = sums [ 8 ] [ i ];

		if ( near <= 0.001f || near >= 0.999f || sums [ 0 ] [ i ] <= 0.0001f || sums [ 1 ] [ i ] <= 0.0001f )
			continue;

		float across = 0.0f;
		float length = 0.0f;

		for ( int32_t c = 0; c < 3; c++ ) {
			float front = sums [ 2 + c ] [ i ] / sums [ 0 ] [ i ];
			float back = sums [ 5 + c ] [ i ] / sums [ 1 ] [ i ];

			across += ( colors [ i * 3 + c ] - back ) * ( front - back );
			length += ( front - back ) * ( front - back );
		}

		if ( length > 0.0025f )
			alpha [ i ] = base::clamp ( across / length, 0.0f, 1.0f );
	}

	if ( smooth > 0.0f ) {
		base::list < float > soft = alpha;

		refine_box ( soft, width, height, 1 );

		for ( int32_t i = 0; i < pixels; i++ )
			alpha [ i ] = base::mix ( alpha [ i ], soft [ i ], smooth );
	}

	for ( int32_t i = 0; i < pixels; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float kept = base::clamp ( alpha [ i ] - choke, 0.0f, 1.0f );

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = linear ( colors [ i * 3 + c ] ) * kept;

		pixel [ 3 ] = kept;
	}
}

void fx::keying_add ( ) {
	kind& refine = catalog_add ( "refine_matte", "Refine matte", "Keying", "Snaps a rough matte, such as one from the roto brush or a key, to the real edges in the picture, keeping fine detail and soft edges.", refine_matte );

	with_number ( refine, "radius", 6.0f, 1.0f, 200.0f, "How far the edge may move to meet the picture, in pixels" );
	with_number ( refine, "smoothness", 10.0f, 0.0f, 100.0f, "Higher follows the picture's edges less closely and softens more" );
	with_number ( refine, "choke", 0.0f, -100.0f, 100.0f, "Shrinks the matte (above 0) or grows it (below 0), in percent" );

	kind& key = catalog_add ( "screen_key", "Screen key", "Keying", "Removes a green or blue screen by how much it stands out from the other colors, and takes the spill out of what is left.", screen_key );

	with_color ( key, "screen", 0x1FB24A, "Color of the screen" );
	with_number ( key, "gain", 100.0f, 0.0f, 400.0f, "How readily the screen turns clear, in percent" );
	with_number ( key, "balance", 50.0f, 0.0f, 100.0f, "Which of the other two colors the screen is compared with more, in percent" );
	with_number ( key, "clip_black", 0.0f, 0.0f, 100.0f, "Matte values below this become fully clear, in percent" );
	with_number ( key, "clip_white", 100.0f, 0.0f, 100.0f, "Matte values above this become fully solid, in percent" );
	with_number ( key, "despill", 100.0f, 0.0f, 100.0f, "How much screen color is taken out of the subject, in percent" );
	with_number ( catalog_add ( "soften_matte", "Soften matte", "Keying", "Blurs only the transparency edge of a layer and leaves its colors sharp.", soften_matte ), "radius", 3.0f, 0.0f, 500.0f, "Softness in pixels" );
	with_number ( with_number ( with_color ( catalog_add ( "edge_tint", "Edge tint", "Keying", "Tints the rim of a keyed subject toward the color of its new background, so it sits in the scene.", edge_tint ), "color", 0x8FB4D8, "Color the rim takes on" ), "width", 6.0f, 0.5f, 400.0f, "Width of the rim in pixels" ), "amount", 60.0f, 0.0f, 100.0f, "Strength in percent" );
}