#include "fx/grades/grades.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::gamma ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float curve = 1.0f / base::most ( values [ 0 ] [ 0 ], 0.01f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::power ( base::most ( rgb [ c ], 0.00001f ), curve );

		color_put ( pixel, rgb );
	}
}

void fx::channel_mixer ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float mixed [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			mixed [ c ] = base::clamp ( values [ c ] [ 0 ] * rgb [ 0 ] + values [ c ] [ 1 ] * rgb [ 1 ] + values [ c ] [ 2 ] * rgb [ 2 ], 0.0f, 1.0f );

		color_put ( pixel, mixed );
	}
}

void fx::shadows_highlights ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float shadows = values [ 0 ] [ 0 ] / 100.0f;
	float highlights = values [ 1 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = luma_of ( rgb );
		float change = shadows * 0.4f * ( 1.0f - light ) * ( 1.0f - light ) - highlights * 0.4f * light * light;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( rgb [ c ] + change, 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::lift_gamma_gain ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float lift = values [ 0 ] [ 0 ] / 100.0f;
	float curve = 1.0f / base::most ( values [ 1 ] [ 0 ], 0.01f );
	float gain = values [ 2 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::power ( base::clamp ( rgb [ c ] * gain + lift * ( 1.0f - rgb [ c ] ), 0.00001f, 1.0f ), curve );

		color_put ( pixel, rgb );
	}
}

void fx::color_replace ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float reach = values [ 2 ] [ 0 ] / 100.0f;
	float soft = base::most ( values [ 3 ] [ 0 ] / 100.0f, 0.0001f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float dr = rgb [ 0 ] - values [ 0 ] [ 0 ];
		float dg = rgb [ 1 ] - values [ 0 ] [ 1 ];
		float db = rgb [ 2 ] - values [ 0 ] [ 2 ];
		float match = 1.0f - base::clamp ( ( base::root ( dr * dr + dg * dg + db * db ) - reach ) / soft, 0.0f, 1.0f );

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( rgb [ c ] + ( values [ 1 ] [ c ] - values [ 0 ] [ c ] ) * match, 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::leave_color ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float reach = values [ 1 ] [ 0 ] / 100.0f;
	float soft = base::most ( values [ 2 ] [ 0 ] / 100.0f, 0.0001f );
	float amount = base::clamp ( values [ 3 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float dr = rgb [ 0 ] - values [ 0 ] [ 0 ];
		float dg = rgb [ 1 ] - values [ 0 ] [ 1 ];
		float db = rgb [ 2 ] - values [ 0 ] [ 2 ];
		float drained = base::clamp ( ( base::root ( dr * dr + dg * dg + db * db ) - reach ) / soft, 0.0f, 1.0f ) * amount;
		float light = luma_of ( rgb );

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::mix ( rgb [ c ], light, drained );

		color_put ( pixel, rgb );
	}
}

void fx::bleach_bypass ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = luma_of ( rgb );

		for ( int32_t c = 0; c < 3; c++ ) {
			float laid = light < 0.5f ? 2.0f * light * rgb [ c ] : 1.0f - 2.0f * ( 1.0f - light ) * ( 1.0f - rgb [ c ] );

			rgb [ c ] = base::clamp ( base::mix ( rgb [ c ], laid, amount ), 0.0f, 1.0f );
		}

		color_put ( pixel, rgb );
	}
}

void fx::s_curve ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, -1.0f, 1.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ ) {
			float steep = rgb [ c ] * rgb [ c ] * ( 3.0f - 2.0f * rgb [ c ] );
			float flat = 0.5f + ( rgb [ c ] - 0.5f ) * 0.5f;

			rgb [ c ] = amount >= 0.0f ? base::mix ( rgb [ c ], steep, amount ) : base::mix ( rgb [ c ], flat, -amount );
		}

		color_put ( pixel, rgb );
	}
}

void fx::fade ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = rgb [ c ] * ( 1.0f - amount * 0.4f ) + amount * 0.2f;

		color_put ( pixel, rgb );
	}
}

int32_t fx::tones_count ( const draw::canvas& picture, int32_t counts [ 256 ] ) {
	int32_t total = 0;

	for ( int32_t i = 0; i < 256; i++ )
		counts [ i ] = 0;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float rgb [ 3 ];

		if ( !color_get ( picture.rgba.data ( ) + i * 4, rgb ) )
			continue;

		counts [ base::clamp ( static_cast < int32_t > ( luma_of ( rgb ) * 255.0f + 0.5f ), 0, 255 ) ]++;
		total++;
	}

	return total;
}

void fx::auto_levels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t counts [ 256 ];
	int32_t total = tones_count ( picture, counts );
	int32_t skip = static_cast < int32_t > ( static_cast < float > ( total ) * base::clamp ( values [ 0 ] [ 0 ], 0.0f, 25.0f ) / 100.0f );
	int32_t low = 0;
	int32_t high = 255;

	for ( int32_t seen = 0; low < 255 && seen + counts [ low ] <= skip; low++ )
		seen += counts [ low ];

	for ( int32_t seen = 0; high > low && seen + counts [ high ] <= skip; high-- )
		seen += counts [ high ];

	if ( total < 1 || high <= low )
		return;

	float from = static_cast < float > ( low ) / 255.0f;
	float span = static_cast < float > ( high - low ) / 255.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( ( rgb [ c ] - from ) / span, 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::equalize ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t counts [ 256 ];
	float spread [ 256 ];
	int32_t total = tones_count ( picture, counts );
	float amount = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	int32_t seen = 0;

	if ( total < 1 )
		return;

	for ( int32_t i = 0; i < 256; i++ ) {
		seen += counts [ i ];
		spread [ i ] = static_cast < float > ( seen ) / static_cast < float > ( total );
	}

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = luma_of ( rgb );
		float change = ( spread [ base::clamp ( static_cast < int32_t > ( light * 255.0f + 0.5f ), 0, 255 ) ] - light ) * amount;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( rgb [ c ] + change, 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::alpha_levels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float low = values [ 0 ] [ 0 ] / 100.0f;
	float high = base::most ( values [ 1 ] [ 0 ] / 100.0f, low + 0.0001f );
	float curve = 1.0f / base::most ( values [ 2 ] [ 0 ], 0.01f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;

		if ( pixel [ 3 ] <= 0.0f )
			continue;

		float cover = base::clamp ( ( pixel [ 3 ] - low ) / ( high - low ), 0.0f, 1.0f );
		float scale = ( cover > 0.0f ? base::power ( cover, curve ) : 0.0f ) / pixel [ 3 ];

		for ( int32_t c = 0; c < 4; c++ )
			pixel [ c ] *= scale;
	}
}

void fx::invert_alpha ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float cover = base::mix ( pixel [ 3 ], 1.0f - pixel [ 3 ], amount );
		float scale = pixel [ 3 ] > 0.0f ? cover / pixel [ 3 ] : 0.0f;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] *= scale;

		pixel [ 3 ] = cover;
	}
}

void fx::unmultiply ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float brightest = base::most ( pixel [ 0 ], base::most ( pixel [ 1 ], pixel [ 2 ] ) );

		pixel [ 3 ] = base::mix ( pixel [ 3 ], base::least ( brightest, pixel [ 3 ] ), amount );
	}
}

void fx::spill_suppress ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t screen = values [ 0 ] [ 0 ] >= 0.5f ? 2 : 1;
	int32_t other = screen == 1 ? 2 : 1;
	float amount = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float limit = ( rgb [ 0 ] + rgb [ other ] ) * 0.5f;

		if ( rgb [ screen ] > limit )
			rgb [ screen ] = base::mix ( rgb [ screen ], limit, amount );

		color_put ( pixel, rgb );
	}
}

void fx::matte_choke ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 0 ] [ 0 ];
	float reach = base::absolute ( amount );
	float soft = base::most ( values [ 1 ] [ 0 ] / 100.0f, 0.02f );
	draw::canvas spread;

	if ( reach < 0.5f )
		return;

	copy_canvas ( picture, spread );
	blur_canvas ( spread, reach * 2.0f, reach * 2.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		const float* wide = spread.rgba.data ( ) + i * 4;
		float cover = base::clamp ( amount > 0.0f ? ( wide [ 3 ] - 0.9f ) / soft + 1.0f : ( wide [ 3 ] - 0.1f ) / soft, 0.0f, 1.0f );

		if ( amount > 0.0f ) {
			float scale = pixel [ 3 ] > 0.0f ? base::least ( cover, pixel [ 3 ] ) / pixel [ 3 ] : 0.0f;

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] *= scale;

			continue;
		}

		if ( cover <= pixel [ 3 ] || wide [ 3 ] <= 0.0f )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = base::least ( pixel [ c ] + wide [ c ] / wide [ 3 ] * ( cover - pixel [ 3 ] ), cover );

		pixel [ 3 ] = cover;
	}
}

void fx::grades_add ( ) {
	with_number ( catalog_add ( "gamma", "Gamma", "Color", "Bends the midtones lighter or darker without moving black or white.", gamma ), "gamma", 1.0f, 0.1f, 5.0f, "Above 1 brightens the midtones, below 1 darkens them" );
	with_color ( with_color ( with_color ( catalog_add ( "channel_mixer", "Channel mixer", "Color", "Builds each output channel from a mix of the red, green and blue inputs.", channel_mixer ), "red", 0xFF0000, "How much red, green and blue go into the red output" ), "green", 0x00FF00, "How much red, green and blue go into the green output" ), "blue", 0x0000FF, "How much red, green and blue go into the blue output" );
	with_number ( with_number ( catalog_add ( "shadows_highlights", "Shadows and highlights", "Color", "Opens up dark areas and pulls back bright ones without touching the midtones.", shadows_highlights ), "shadows", 30.0f, -100.0f, 100.0f, "Lift for dark areas, -100 to 100" ), "highlights", 30.0f, -100.0f, 100.0f, "Recovery for bright areas, -100 to 100" );
	with_number ( with_number ( with_number ( catalog_add ( "lift_gamma_gain", "Lift, gamma, gain", "Color", "The three classic grading controls: black level, midtone curve and white level.", lift_gamma_gain ), "lift", 0.0f, -100.0f, 100.0f, "Raises or lowers the blacks, in percent" ), "gamma", 1.0f, 0.1f, 5.0f, "Midtone curve; above 1 brightens" ), "gain", 100.0f, 0.0f, 400.0f, "Scales the whites, in percent" );
	with_number ( with_number ( with_color ( with_color ( catalog_add ( "color_replace", "Replace color", "Color", "Changes one color into another and keeps its shading.", color_replace ), "from", 0xE5484D, "Color to change" ), "to", 0x3E7BD6, "Color it becomes" ), "tolerance", 30.0f, 0.0f, 200.0f, "How far from the color still counts, in percent" ), "softness", 10.0f, 0.0f, 100.0f, "Width of the soft edge, in percent" );
	with_number ( with_number ( with_number ( with_color ( catalog_add ( "leave_color", "Leave color", "Color", "Keeps one color and drains the rest to gray.", leave_color ), "color", 0xE5484D, "Color to keep" ), "tolerance", 30.0f, 0.0f, 200.0f, "How far from the color still counts, in percent" ), "softness", 10.0f, 0.0f, 100.0f, "Width of the soft edge, in percent" ), "amount", 100.0f, 0.0f, 100.0f, "How much the other colors are drained, in percent" );
	with_number ( catalog_add ( "bleach_bypass", "Bleach bypass", "Color", "The harsh, silvery film look: more contrast and less color.", bleach_bypass ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( catalog_add ( "s_curve", "S-curve", "Color", "Adds contrast with a smooth curve that protects black and white, or flattens it.", s_curve ), "amount", 50.0f, -100.0f, 100.0f, "Positive adds contrast, negative flattens" );
	with_number ( catalog_add ( "fade", "Fade", "Color", "Lifts the blacks and lowers the whites for a washed, faded look.", fade ), "amount", 30.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( catalog_add ( "auto_levels", "Auto levels", "Color", "Stretches the tones so the darkest become black and the brightest white.", auto_levels ), "clip", 0.5f, 0.0f, 25.0f, "Percent of the darkest and brightest pixels to ignore" );
	with_number ( catalog_add ( "equalize", "Equalize", "Color", "Spreads the tones evenly from dark to light to bring out detail.", equalize ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( with_number ( with_number ( catalog_add ( "alpha_levels", "Alpha levels", "Keying", "Tightens or softens the transparency of a layer.", alpha_levels ), "black", 0.0f, 0.0f, 100.0f, "Opacity that becomes fully transparent, in percent" ), "white", 100.0f, 0.0f, 100.0f, "Opacity that becomes fully solid, in percent" ), "gamma", 1.0f, 0.1f, 10.0f, "Curve for the values in between" );
	with_number ( catalog_add ( "invert_alpha", "Invert alpha", "Keying", "Swaps the solid and transparent parts of a layer.", invert_alpha ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( catalog_add ( "unmultiply", "Unmultiply", "Keying", "Turns black into transparency, for fire, smoke and light shot on black.", unmultiply ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( with_number ( catalog_add ( "spill_suppress", "Spill suppressor", "Keying", "Removes the green or blue cast a screen leaves on the subject.", spill_suppress ), "blue_screen", 0.0f, 0.0f, 1.0f, "0 for a green screen, 1 for a blue screen" ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( with_number ( catalog_add ( "matte_choke", "Matte choker", "Keying", "Shrinks or grows the edge of a layer's transparency.", matte_choke ), "amount", 2.0f, -50.0f, 50.0f, "Pixels to shrink the edge by; negative grows it" ), "softness", 20.0f, 0.0f, 100.0f, "Softness of the new edge, in percent" );
}