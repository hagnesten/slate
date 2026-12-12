#include "fx/tones/tones.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::tone_blend ( float rgb [ 3 ], const float made [ 3 ], float amount ) {
	for ( int32_t c = 0; c < 3; c++ )
		rgb [ c ] = base::clamp ( rgb [ c ] + ( made [ c ] - rgb [ c ] ) * amount, 0.0f, 1.0f );
}

void fx::night_vision ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gain = values [ 0 ] [ 0 ] / 100.0f;
	float amount = values [ 1 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = base::clamp ( luma_of ( rgb ) * gain, 0.0f, 1.0f );
		float made [ 3 ] = { light * 0.18f, light, light * 0.22f };

		tone_blend ( rgb, made, amount );
		color_put ( pixel, rgb );
	}
}

void fx::cross_process ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 0 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float made [ 3 ] = {
			rgb [ 0 ] * rgb [ 0 ] * ( 3.0f - 2.0f * rgb [ 0 ] ),
			base::power ( base::most ( rgb [ 1 ], 0.00001f ), 0.85f ),
			0.15f + rgb [ 2 ] * 0.6f
		};

		tone_blend ( rgb, made, amount );
		color_put ( pixel, rgb );
	}
}

void fx::teal_orange ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 0 ] [ 0 ] / 100.0f;
	float balance = values [ 1 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = luma_of ( rgb );
		float warm = base::clamp ( ( light - 0.5f + balance * 0.5f ) * 2.0f, -1.0f, 1.0f );
		float made [ 3 ] = { rgb [ 0 ] + warm * 0.12f, rgb [ 1 ] + ( warm > 0.0f ? warm * 0.03f : -warm * 0.05f ), rgb [ 2 ] - warm * 0.14f };

		tone_blend ( rgb, made, amount );
		color_put ( pixel, rgb );
	}
}

void fx::duotone ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 2 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float made [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = luma_of ( rgb );

		for ( int32_t c = 0; c < 3; c++ )
			made [ c ] = values [ 0 ] [ c ] + ( values [ 1 ] [ c ] - values [ 0 ] [ c ] ) * light;

		tone_blend ( rgb, made, amount );
		color_put ( pixel, rgb );
	}
}

void fx::film_negative ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float mask = values [ 0 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float made [ 3 ] = { 1.0f - rgb [ 0 ] * ( 1.0f - mask * 0.15f ), ( 1.0f - rgb [ 1 ] ) * ( 1.0f - mask * 0.35f ), ( 1.0f - rgb [ 2 ] ) * ( 1.0f - mask * 0.7f ) };

		tone_blend ( rgb, made, 1.0f );
		color_put ( pixel, rgb );
	}
}

void fx::infrared ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 0 ] [ 0 ] / 100.0f;
	float tint = values [ 1 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = base::clamp ( rgb [ 1 ] * 1.6f - rgb [ 0 ] * 0.3f - rgb [ 2 ] * 0.3f, 0.0f, 1.0f );
		float made [ 3 ] = { light + tint * 0.12f * ( 1.0f - light ), light, light - tint * 0.08f * light };

		tone_blend ( rgb, made, amount );
		color_put ( pixel, rgb );
	}
}

void fx::cyanotype ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 0 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = luma_of ( rgb );
		float made [ 3 ] = { 0.02f + light * 0.88f, 0.16f + light * 0.78f, 0.33f + light * 0.65f };

		tone_blend ( rgb, made, amount );
		color_put ( pixel, rgb );
	}
}

void fx::two_strip ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 0 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float cool = ( rgb [ 1 ] + rgb [ 2 ] ) * 0.5f;
		float made [ 3 ] = { rgb [ 0 ], cool, cool };

		tone_blend ( rgb, made, amount );
		color_put ( pixel, rgb );
	}
}

void fx::pastel ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 0 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float made [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = luma_of ( rgb );

		for ( int32_t c = 0; c < 3; c++ )
			made [ c ] = 0.28f + ( light + ( rgb [ c ] - light ) * 0.6f ) * 0.7f;

		tone_blend ( rgb, made, amount );
		color_put ( pixel, rgb );
	}
}

void fx::four_shade ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float made [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float step = base::floor ( base::clamp ( luma_of ( rgb ), 0.0f, 0.999f ) * 4.0f ) / 3.0f;

		for ( int32_t c = 0; c < 3; c++ )
			made [ c ] = values [ 0 ] [ c ] + ( values [ 1 ] [ c ] - values [ 0 ] [ c ] ) * step;

		tone_blend ( rgb, made, 1.0f );
		color_put ( pixel, rgb );
	}
}

void fx::luma_invert ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 0 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float hsl [ 3 ];
		float made [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		to_hsl ( rgb, hsl );
		hsl [ 2 ] = 1.0f - hsl [ 2 ];
		from_hsl ( hsl, made );
		tone_blend ( rgb, made, amount );
		color_put ( pixel, rgb );
	}
}

void fx::zone_saturation ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float shadows = values [ 0 ] [ 0 ] / 100.0f;
	float highlights = values [ 1 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float made [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = luma_of ( rgb );
		float scale = shadows + ( highlights - shadows ) * base::clamp ( light, 0.0f, 1.0f );

		for ( int32_t c = 0; c < 3; c++ )
			made [ c ] = light + ( rgb [ c ] - light ) * scale;

		tone_blend ( rgb, made, 1.0f );
		color_put ( pixel, rgb );
	}
}

void fx::dehaze ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 0.95f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float made [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			made [ c ] = ( rgb [ c ] - values [ 0 ] [ c ] * amount ) / ( 1.0f - amount );

		tone_blend ( rgb, made, 1.0f );
		color_put ( pixel, rgb );
	}
}

void fx::log_convert ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	bool flatten = values [ 0 ] [ 0 ] >= 0.5f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float made [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ ) {
			if ( flatten )
				made [ c ] = base::logarithm ( 1.0f + rgb [ c ] * 63.0f ) / base::logarithm ( 64.0f );
			else
				made [ c ] = ( base::exponent ( rgb [ c ] * base::logarithm ( 64.0f ) ) - 1.0f ) / 63.0f;
		}

		tone_blend ( rgb, made, 1.0f );
		color_put ( pixel, rgb );
	}
}

void fx::tone_map ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gain = base::power ( 2.0f, values [ 0 ] [ 0 ] );
	float white = ( 1.0f + gain ) / gain;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float made [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			made [ c ] = rgb [ c ] * gain / ( 1.0f + rgb [ c ] * gain ) * white;

		tone_blend ( rgb, made, 1.0f );
		color_put ( pixel, rgb );
	}
}

void fx::color_blind ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	const float kinds [ 3 ] [ 9 ] = {
		{ 0.567f, 0.433f, 0.0f, 0.558f, 0.442f, 0.0f, 0.0f, 0.242f, 0.758f },
		{ 0.625f, 0.375f, 0.0f, 0.7f, 0.3f, 0.0f, 0.0f, 0.3f, 0.7f },
		{ 0.95f, 0.05f, 0.0f, 0.0f, 0.433f, 0.567f, 0.0f, 0.475f, 0.525f }
	};
	const float* mix = kinds [ base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 0, 2 ) ];
	float amount = values [ 1 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float made [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			made [ c ] = mix [ c * 3 ] * rgb [ 0 ] + mix [ c * 3 + 1 ] * rgb [ 1 ] + mix [ c * 3 + 2 ] * rgb [ 2 ];

		tone_blend ( rgb, made, amount );
		color_put ( pixel, rgb );
	}
}

void fx::tones_add ( ) {
	with_number ( with_number ( catalog_add ( "night_vision", "Night vision", "Color", "The green glow of an image intensifier.", night_vision ), "gain", 160.0f, 0.0f, 800.0f, "Brightness boost in percent" ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( catalog_add ( "cross_process", "Cross process", "Color", "Slide film developed in the wrong chemistry: hard reds, yellow highlights, blue shadows.", cross_process ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( with_number ( catalog_add ( "teal_orange", "Teal and orange", "Color", "Pushes shadows toward teal and highlights toward orange, the blockbuster grade.", teal_orange ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" ), "balance", 0.0f, -100.0f, 100.0f, "Moves the split toward the shadows or the highlights" );
	with_number ( with_color ( with_color ( catalog_add ( "duotone", "Duotone", "Color", "Maps dark to one color and light to another.", duotone ), "dark", 0x1B2A49, "Color for the darkest tones" ), "light", 0xF2D7A0, "Color for the brightest tones" ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( catalog_add ( "film_negative", "Film negative", "Color", "Turns the picture into a color negative, with the orange base of real film stock.", film_negative ), "base", 60.0f, 0.0f, 100.0f, "Strength of the orange base, in percent" );
	with_number ( with_number ( catalog_add ( "infrared", "Infrared", "Color", "Black and white as infrared film sees it: bright leaves, dark skies.", infrared ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" ), "warmth", 0.0f, 0.0f, 100.0f, "Adds a warm tone to the shadows" );
	with_number ( catalog_add ( "cyanotype", "Cyanotype", "Color", "The deep blue of an old sun print.", cyanotype ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( catalog_add ( "two_strip", "Two-strip color", "Color", "Early color film that only knew red and blue-green.", two_strip ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( catalog_add ( "pastel", "Pastel", "Color", "Lifts the darks and softens the colors into a chalky, light palette.", pastel ), "amount", 70.0f, 0.0f, 100.0f, "Strength in percent" );
	with_color ( with_color ( catalog_add ( "four_shade", "Four shades", "Color", "Reduces the picture to four steps between two colors, like an old handheld screen.", four_shade ), "dark", 0x0F380F, "Color of the darkest step" ), "light", 0x9BBC0F, "Color of the lightest step" );
	with_number ( catalog_add ( "luma_invert", "Invert lightness", "Color", "Swaps light and dark but keeps every hue, so a white page turns dark without changing its colors.", luma_invert ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( with_number ( catalog_add ( "zone_saturation", "Saturation by tone", "Color", "Sets how colorful the shadows and the highlights are, separately.", zone_saturation ), "shadows", 60.0f, 0.0f, 300.0f, "Saturation of the dark tones, in percent" ), "highlights", 120.0f, 0.0f, 300.0f, "Saturation of the bright tones, in percent" );
	with_number ( with_color ( catalog_add ( "dehaze", "Dehaze", "Color", "Removes a veil of haze by taking its color back out of the picture.", dehaze ), "haze", 0xC8D2DC, "Color of the haze" ), "amount", 30.0f, 0.0f, 95.0f, "How much haze to remove, in percent" );
	with_number ( catalog_add ( "log_convert", "Log convert", "Color", "Expands flat log footage to normal contrast, or flattens normal footage to log.", log_convert ), "flatten", 0.0f, 0.0f, 1.0f, "0 expands log footage, 1 flattens to log" );
	with_number ( catalog_add ( "tone_map", "Tone map", "Color", "Raises exposure while rolling the highlights off smoothly instead of clipping them.", tone_map ), "stops", 1.0f, -4.0f, 6.0f, "Exposure change in stops" );
	with_number ( with_number ( catalog_add ( "color_blind", "Color blindness preview", "Color", "Shows the picture roughly as someone with a color vision deficiency sees it, to check a design.", color_blind ), "kind", 0.0f, 0.0f, 2.0f, "0 red-weak, 1 green-weak, 2 blue-weak" ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
}