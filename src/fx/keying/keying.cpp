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

void fx::keying_add ( ) {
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