#include "fx/colors/colors.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::brightness_contrast ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float shift = values [ 0 ] [ 0 ] / 100.0f;
	float gain = values [ 1 ] [ 0 ] >= 0.0f ? 1.0f + values [ 1 ] [ 0 ] / 50.0f : 1.0f + values [ 1 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( ( rgb [ c ] - 0.5f ) * gain + 0.5f + shift, 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::hue_saturation ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float hsl [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		to_hsl ( rgb, hsl );
		hsl [ 0 ] += values [ 0 ] [ 0 ];
		hsl [ 1 ] = base::clamp ( hsl [ 1 ] * ( 1.0f + values [ 1 ] [ 0 ] / 100.0f ), 0.0f, 1.0f );
		hsl [ 2 ] = base::clamp ( hsl [ 2 ] + values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
		from_hsl ( hsl, rgb );
		color_put ( pixel, rgb );
	}
}

void fx::levels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float low = values [ 0 ] [ 0 ] / 100.0f;
	float high = base::most ( values [ 1 ] [ 0 ] / 100.0f, low + 0.0001f );
	float curve = 1.0f / base::most ( values [ 2 ] [ 0 ], 0.01f );
	float out_low = values [ 3 ] [ 0 ] / 100.0f;
	float out_high = values [ 4 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( base::mix ( out_low, out_high, base::power ( base::clamp ( ( rgb [ c ] - low ) / ( high - low ), 0.0f, 1.0f ), curve ) ), 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::exposure ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gain = base::power ( 2.0f, values [ 0 ] [ 0 ] );
	float lift = values [ 1 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;

		for ( int32_t c = 0; c < 3 && pixel [ 3 ] > 0.0f; c++ )
			pixel [ c ] = base::clamp ( pixel [ c ] * gain + lift * pixel [ 3 ], 0.0f, pixel [ 3 ] );
	}
}

void fx::invert ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::mix ( rgb [ c ], 1.0f - rgb [ c ], amount );

		color_put ( pixel, rgb );
	}
}

void fx::tint ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = luma_of ( rgb );

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::mix ( rgb [ c ], base::mix ( values [ 0 ] [ c ], values [ 1 ] [ c ], light ), amount );

		color_put ( pixel, rgb );
	}
}

void fx::tritone ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = luma_of ( rgb );

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = light < 0.5f ? base::mix ( values [ 0 ] [ c ], values [ 1 ] [ c ], light * 2.0f ) : base::mix ( values [ 1 ] [ c ], values [ 2 ] [ c ], light * 2.0f - 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::fill ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::mix ( rgb [ c ], values [ 0 ] [ c ], amount );

		color_put ( pixel, rgb );
	}
}

void fx::posterize ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float steps = base::clamp ( base::round ( values [ 0 ] [ 0 ] ), 2.0f, 256.0f ) - 1.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::round ( rgb [ c ] * steps ) / steps;

		color_put ( pixel, rgb );
	}
}

void fx::threshold ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float level = values [ 0 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float made = luma_of ( rgb ) >= level ? 1.0f : 0.0f;

		rgb [ 0 ] = made;
		rgb [ 1 ] = made;
		rgb [ 2 ] = made;
		color_put ( pixel, rgb );
	}
}

void fx::black_white ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = luma_of ( rgb );

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::mix ( rgb [ c ], light, amount );

		color_put ( pixel, rgb );
	}
}

void fx::color_balance ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( rgb [ c ] + values [ c ] [ 0 ] / 100.0f, 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::vibrance ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 0 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float high = base::most ( rgb [ 0 ], base::most ( rgb [ 1 ], rgb [ 2 ] ) );
		float low = base::least ( rgb [ 0 ], base::least ( rgb [ 1 ], rgb [ 2 ] ) );
		float light = luma_of ( rgb );
		float push = 1.0f + amount * ( 1.0f - ( high - low ) );

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( light + ( rgb [ c ] - light ) * push, 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::temperature ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float warm = values [ 0 ] [ 0 ] / 100.0f * 0.3f;
	float green = values [ 1 ] [ 0 ] / 100.0f * 0.3f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		rgb [ 0 ] = base::clamp ( rgb [ 0 ] * ( 1.0f + warm ), 0.0f, 1.0f );
		rgb [ 1 ] = base::clamp ( rgb [ 1 ] * ( 1.0f - green ), 0.0f, 1.0f );
		rgb [ 2 ] = base::clamp ( rgb [ 2 ] * ( 1.0f - warm ), 0.0f, 1.0f );
		color_put ( pixel, rgb );
	}
}

void fx::sepia ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float r = base::least ( rgb [ 0 ] * 0.393f + rgb [ 1 ] * 0.769f + rgb [ 2 ] * 0.189f, 1.0f );
		float g = base::least ( rgb [ 0 ] * 0.349f + rgb [ 1 ] * 0.686f + rgb [ 2 ] * 0.168f, 1.0f );
		float b = base::least ( rgb [ 0 ] * 0.272f + rgb [ 1 ] * 0.534f + rgb [ 2 ] * 0.131f, 1.0f );

		rgb [ 0 ] = base::mix ( rgb [ 0 ], r, amount );
		rgb [ 1 ] = base::mix ( rgb [ 1 ], g, amount );
		rgb [ 2 ] = base::mix ( rgb [ 2 ], b, amount );
		color_put ( pixel, rgb );
	}
}

void fx::solarize ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float level = values [ 0 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = rgb [ c ] > level ? 1.0f - rgb [ c ] : rgb [ c ];

		color_put ( pixel, rgb );
	}
}

void fx::luma_key ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float level = values [ 0 ] [ 0 ] / 100.0f;
	float soft = base::most ( values [ 1 ] [ 0 ] / 100.0f, 0.0001f );
	bool bright = values [ 2 ] [ 0 ] >= 0.5f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = luma_of ( rgb );
		float keep = base::clamp ( bright ? ( level - light ) / soft + 1.0f : ( light - level ) / soft, 0.0f, 1.0f );

		for ( int32_t c = 0; c < 4; c++ )
			pixel [ c ] *= keep;
	}
}

void fx::color_key ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float reach = values [ 1 ] [ 0 ] / 100.0f;
	float soft = base::most ( values [ 2 ] [ 0 ] / 100.0f, 0.0001f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float dr = rgb [ 0 ] - values [ 0 ] [ 0 ];
		float dg = rgb [ 1 ] - values [ 0 ] [ 1 ];
		float db = rgb [ 2 ] - values [ 0 ] [ 2 ];
		float far = base::root ( dr * dr + dg * dg + db * db );
		float keep = base::clamp ( ( far - reach ) / soft, 0.0f, 1.0f );

		for ( int32_t c = 0; c < 4; c++ )
			pixel [ c ] *= keep;
	}
}

void fx::colors_add ( ) {
	with_shade ( with_number ( with_number ( catalog_add ( "brightness_contrast", "Brightness and contrast", "Color", "Makes the layer lighter or darker and stretches or flattens its tones.", brightness_contrast ), "brightness", 0.0f, -100.0f, 100.0f, "Lighter or darker, -100 to 100" ), "contrast", 0.0f, -100.0f, 100.0f, "Flatter or punchier, -100 to 100" ),
		"c = encode(under / max(under.w, 0.00000001));"
		"gain = mix(1 + p1.x / 100, 1 + p1.x / 50, step(0, p1.x));"
		"c = clamp((c - 0.5) * gain + 0.5 + p0.x / 100, 0, 1);"
		"rgb = decode(c) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );
	with_number ( with_number ( with_number ( catalog_add ( "hue_saturation", "Hue and saturation", "Color", "Rotates colors around the wheel and changes how vivid and how light they are.", hue_saturation ), "hue", 0.0f, -3600.0f, 3600.0f, "Rotation in degrees" ), "saturation", 0.0f, -100.0f, 100.0f, "Less or more color, -100 to 100" ), "lightness", 0.0f, -100.0f, 100.0f, "Darker or lighter, -100 to 100" );

	kind& level = catalog_add ( "levels", "Levels", "Color", "Sets the black point, white point and midtone curve, then the output range.", levels );

	with_number ( level, "black", 0.0f, 0.0f, 100.0f, "Input value that becomes black, in percent" );
	with_number ( level, "white", 100.0f, 0.0f, 100.0f, "Input value that becomes white, in percent" );
	with_number ( level, "gamma", 1.0f, 0.1f, 10.0f, "Midtone curve; above 1 brightens" );
	with_number ( level, "out_black", 0.0f, 0.0f, 100.0f, "Darkest output, in percent" );
	with_number ( level, "out_white", 100.0f, 0.0f, 100.0f, "Brightest output, in percent" );
	with_shade ( level,
		"c = encode(under / max(under.w, 0.00000001));"
		"low = p0.x / 100;"
		"high = max(p1.x / 100, low + 0.0001);"
		"c = clamp((c - low) / (high - low), 0, 1);"
		"c = clamp(mix(p3.x / 100, p4.x / 100, pow(c, 1 / max(p2.x, 0.01))), 0, 1);"
		"rgb = decode(c) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );
	with_shade ( with_number ( with_number ( catalog_add ( "exposure", "Exposure", "Color", "Brightens or darkens in photographic stops, in linear light.", exposure ), "stops", 0.0f, -10.0f, 10.0f, "Stops; each one doubles the light" ), "offset", 0.0f, -100.0f, 100.0f, "Lift added to every pixel, in percent" ),
		"rgb = clamp(under * exp2(p0.x) + under.w * (p1.x / 100), 0, under.w);"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );
	with_shade ( with_number ( catalog_add ( "invert", "Invert", "Color", "Turns every color into its opposite.", invert ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" ),
		"c = encode(under / max(under.w, 0.00000001));"
		"c = mix(c, 1 - c, clamp(p0.x / 100, 0, 1));"
		"rgb = decode(c) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );
	with_number ( with_color ( with_color ( catalog_add ( "tint", "Tint", "Color", "Maps dark tones to one color and light tones to another.", tint ), "dark", 0x000000, "Color for the darkest tones" ), "light", 0xFFFFFF, "Color for the lightest tones" ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_color ( with_color ( with_color ( catalog_add ( "tritone", "Tritone", "Color", "Maps shadows, midtones and highlights to three colors.", tritone ), "shadows", 0x14181D, "Color for shadows" ), "midtones", 0xB98A4E, "Color for midtones" ), "highlights", 0xFFF4D6, "Color for highlights" );
	with_number ( with_color ( catalog_add ( "fill", "Fill", "Color", "Replaces the layer's colors with one color, keeping its shape.", fill ), "color", 0xE6C34A, "Fill color" ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( catalog_add ( "posterize", "Posterize", "Color", "Reduces each channel to a few flat steps.", posterize ), "levels", 4.0f, 2.0f, 256.0f, "Steps per channel" );
	with_number ( catalog_add ( "threshold", "Threshold", "Color", "Turns the layer pure black and white around a brightness level.", threshold ), "level", 50.0f, 0.0f, 100.0f, "Brightness that splits black from white, in percent" );
	with_number ( catalog_add ( "black_white", "Black and white", "Color", "Removes color, keeping brightness.", black_white ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( with_number ( with_number ( catalog_add ( "color_balance", "Color balance", "Color", "Adds or removes red, green and blue.", color_balance ), "red", 0.0f, -100.0f, 100.0f, "Red shift, -100 to 100" ), "green", 0.0f, -100.0f, 100.0f, "Green shift, -100 to 100" ), "blue", 0.0f, -100.0f, 100.0f, "Blue shift, -100 to 100" );
	with_number ( catalog_add ( "vibrance", "Vibrance", "Color", "Boosts muted colors more than vivid ones.", vibrance ), "amount", 50.0f, -100.0f, 100.0f, "Strength, -100 to 100" );
	with_number ( with_number ( catalog_add ( "temperature", "Temperature", "Color", "Warms or cools the picture and shifts it between green and magenta.", temperature ), "warmth", 0.0f, -100.0f, 100.0f, "Cooler to warmer, -100 to 100" ), "tint", 0.0f, -100.0f, 100.0f, "Green to magenta, -100 to 100" );
	with_number ( catalog_add ( "sepia", "Sepia", "Color", "Gives the layer a warm brown, old-photograph tone.", sepia ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( catalog_add ( "solarize", "Solarize", "Color", "Inverts only the tones brighter than a level.", solarize ), "level", 50.0f, 0.0f, 100.0f, "Brightness above which tones invert, in percent" );
	with_number ( with_number ( with_number ( catalog_add ( "luma_key", "Luma key", "Keying", "Makes dark or bright areas transparent.", luma_key ), "level", 10.0f, 0.0f, 100.0f, "Brightness where the cut happens, in percent" ), "softness", 10.0f, 0.0f, 100.0f, "Width of the soft edge, in percent" ), "key_bright", 0.0f, 0.0f, 1.0f, "0 removes dark areas, 1 removes bright areas" );
	with_number ( with_number ( with_color ( catalog_add ( "color_key", "Color key", "Keying", "Makes one color transparent, such as a green screen.", color_key ), "color", 0x00FF00, "Color to remove" ), "tolerance", 30.0f, 0.0f, 200.0f, "How far from the color still counts, in percent" ), "softness", 10.0f, 0.0f, 100.0f, "Width of the soft edge, in percent" );
}