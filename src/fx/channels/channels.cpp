#include "fx/channels/channels.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::shift_channels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float made [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ ) {
			int32_t from = base::clamp ( static_cast < int32_t > ( values [ c ] [ 0 ] + 0.5f ), 0, 4 );

			made [ c ] = from < 3 ? rgb [ from ] : from == 3 ? luma_of ( rgb ) : pixel [ 3 ];
		}

		color_put ( pixel, made );
	}
}

void fx::minimax ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	int32_t reach = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 0, 64 );
	bool grow = values [ 1 ] [ 0 ] >= 0.5f;

	if ( reach < 1 )
		return;

	for ( int32_t pass = 0; pass < 2; pass++ ) {
		copy_canvas ( picture, source );

		for ( int32_t y = 0; y < picture.height; y++ ) {
			for ( int32_t x = 0; x < picture.width; x++ ) {
				float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

				for ( int32_t k = -reach; k <= reach; k++ ) {
					int32_t from_x = base::clamp ( pass == 0 ? x + k : x, 0, picture.width - 1 );
					int32_t from_y = base::clamp ( pass == 1 ? y + k : y, 0, picture.height - 1 );
					const float* other = source.rgba.data ( ) + ( from_y * picture.width + from_x ) * 4;

					for ( int32_t c = 0; c < 4; c++ )
						pixel [ c ] = grow ? base::most ( pixel [ c ], other [ c ] ) : base::least ( pixel [ c ], other [ c ] );
				}
			}
		}
	}
}

void fx::alpha_from_luma ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	bool flipped = values [ 0 ] [ 0 ] >= 0.5f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float keep = flipped ? 1.0f - luma_of ( rgb ) : luma_of ( rgb );

		for ( int32_t c = 0; c < 4; c++ )
			pixel [ c ] *= keep;
	}
}

void fx::channel_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas soft;

	for ( int32_t c = 0; c < 3; c++ ) {
		if ( values [ c ] [ 0 ] < 0.5f )
			continue;

		copy_canvas ( picture, soft );
		blur_canvas ( soft, values [ c ] [ 0 ], values [ c ] [ 0 ] );

		for ( int32_t i = 0; i < picture.width * picture.height; i++ )
			picture.rgba [ i * 4 + c ] = base::least ( soft.rgba [ i * 4 + c ], picture.rgba [ i * 4 + 3 ] );
	}
}

void fx::solid_composite ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float cover = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float under = ( 1.0f - pixel [ 3 ] ) * cover;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] += linear ( values [ 0 ] [ c ] ) * under;

		pixel [ 3 ] += under;
	}
}

void fx::hue_key ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float wide = base::most ( values [ 1 ] [ 0 ], 0.1f );
	float soft = base::most ( values [ 2 ] [ 0 ], 0.1f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float hsl [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		to_hsl ( rgb, hsl );

		float apart = base::absolute ( hsl [ 0 ] - values [ 0 ] [ 0 ] );

		apart = apart > 180.0f ? 360.0f - apart : apart;

		float keep = base::most ( base::clamp ( ( apart - wide ) / soft, 0.0f, 1.0f ), 1.0f - base::clamp ( hsl [ 1 ] * 4.0f, 0.0f, 1.0f ) );

		for ( int32_t c = 0; c < 4; c++ )
			pixel [ c ] *= keep;
	}
}

void fx::extract ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float low = values [ 0 ] [ 0 ] / 100.0f;
	float high = values [ 1 ] [ 0 ] / 100.0f;
	float soft = base::most ( values [ 2 ] [ 0 ] / 100.0f, 0.0001f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = luma_of ( rgb );
		float keep = base::clamp ( ( light - low ) / soft + 1.0f, 0.0f, 1.0f ) * base::clamp ( ( high - light ) / soft + 1.0f, 0.0f, 1.0f );

		for ( int32_t c = 0; c < 4; c++ )
			pixel [ c ] *= keep;
	}
}

void fx::hue_cycle ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float turns = values [ 0 ] [ 0 ];
	float phase = values [ 1 ] [ 0 ] + static_cast < float > ( when.time ) * values [ 2 ] [ 0 ] * 360.0f;
	float amount = base::clamp ( values [ 3 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float made [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float hsl [ 3 ] = { luma_of ( rgb ) * turns * 360.0f + phase, 0.85f, 0.5f };

		from_hsl ( hsl, made );

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::mix ( rgb [ c ], made [ c ], amount );

		color_put ( pixel, rgb );
	}
}

void fx::thermal ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	const float stops [ 6 ] [ 3 ] = { { 0.0f, 0.0f, 0.1f }, { 0.25f, 0.0f, 0.6f }, { 0.85f, 0.1f, 0.35f }, { 1.0f, 0.55f, 0.0f }, { 1.0f, 0.9f, 0.3f }, { 1.0f, 1.0f, 1.0f } };
	float amount = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float place = base::clamp ( luma_of ( rgb ), 0.0f, 1.0f ) * 5.0f;
		int32_t at = base::least ( static_cast < int32_t > ( place ), 4 );

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::mix ( rgb [ c ], base::mix ( stops [ at ] [ c ], stops [ at + 1 ] [ c ], place - static_cast < float > ( at ) ), amount );

		color_put ( pixel, rgb );
	}
}

void fx::photo_filter ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float density = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float tinted [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float before = luma_of ( rgb );

		for ( int32_t c = 0; c < 3; c++ )
			tinted [ c ] = rgb [ c ] * base::mix ( 1.0f, values [ 0 ] [ c ], density );

		float gain = luma_of ( tinted ) > 0.0001f ? before / luma_of ( tinted ) : 1.0f;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( tinted [ c ] * gain, 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::white_balance ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gray = luma_of ( values [ 0 ] );
	float gains [ 3 ];

	for ( int32_t c = 0; c < 3; c++ )
		gains [ c ] = base::clamp ( gray / base::most ( values [ 0 ] [ c ], 0.02f ), 0.1f, 10.0f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( rgb [ c ] * gains [ c ], 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::split_tone ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float balance = values [ 3 ] [ 0 ] / 200.0f + 0.5f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = luma_of ( rgb );
		float upper = base::clamp ( ( light - balance ) * 2.0f + 0.5f, 0.0f, 1.0f );

		for ( int32_t c = 0; c < 3; c++ ) {
			float toned = base::mix ( values [ 0 ] [ c ], values [ 1 ] [ c ], upper );

			rgb [ c ] = base::clamp ( base::mix ( rgb [ c ], light + ( toned - luma_of ( upper > 0.5f ? values [ 1 ] : values [ 0 ] ) ), amount * 0.5f ), 0.0f, 1.0f );
		}

		color_put ( pixel, rgb );
	}
}

void fx::luma_contrast ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gain = values [ 0 ] [ 0 ] >= 0.0f ? 1.0f + values [ 0 ] [ 0 ] / 50.0f : 1.0f + values [ 0 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = luma_of ( rgb );
		float change = ( light - 0.5f ) * gain + 0.5f - light;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( rgb [ c ] + change, 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::clamp_levels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float low = values [ 0 ] [ 0 ] / 100.0f;
	float high = base::most ( values [ 1 ] [ 0 ] / 100.0f, low );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( rgb [ c ], low, high );

		color_put ( pixel, rgb );
	}
}

void fx::gamma_channels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::power ( base::most ( rgb [ c ], 0.00001f ), 1.0f / base::most ( values [ c ] [ 0 ], 0.01f ) );

		color_put ( pixel, rgb );
	}
}

void fx::gain_channels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( rgb [ c ] * values [ c ] [ 0 ] / 100.0f + values [ 3 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::threshold_color ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float level = values [ 2 ] [ 0 ] / 100.0f;
	float soft = base::most ( values [ 3 ] [ 0 ] / 100.0f, 0.0001f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float upper = base::clamp ( ( luma_of ( rgb ) - level ) / soft + 0.5f, 0.0f, 1.0f );

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::mix ( values [ 0 ] [ c ], values [ 1 ] [ c ], upper );

		color_put ( pixel, rgb );
	}
}

void fx::channels_add ( ) {
	with_number ( with_number ( with_number ( catalog_add ( "shift_channels", "Shift channels", "Channel", "Fills each of red, green and blue from another channel, the brightness or the transparency.", shift_channels ), "red_from", 0.0f, 0.0f, 4.0f, "Source for red: 0 red, 1 green, 2 blue, 3 brightness, 4 alpha" ), "green_from", 1.0f, 0.0f, 4.0f, "Source for green, numbered the same way" ), "blue_from", 2.0f, 0.0f, 4.0f, "Source for blue, numbered the same way" );
	with_number ( with_number ( catalog_add ( "minimax", "Minimax", "Channel", "Grows the bright or the dark parts of the picture outward, which thickens or thins shapes.", minimax ), "radius", 2.0f, 0.0f, 64.0f, "How far to grow, in pixels" ), "grow_bright", 1.0f, 0.0f, 1.0f, "1 spreads bright and solid areas, 0 spreads dark and clear ones" );
	with_number ( catalog_add ( "alpha_from_luma", "Alpha from brightness", "Channel", "Makes the layer more transparent where it is darker, or the other way around.", alpha_from_luma ), "invert", 0.0f, 0.0f, 1.0f, "1 makes bright areas transparent instead" );
	with_number ( with_number ( with_number ( catalog_add ( "channel_blur", "Channel blur", "Channel", "Blurs red, green and blue by different amounts for soft color fringes.", channel_blur ), "red", 8.0f, 0.0f, 500.0f, "Blur radius for red, in pixels" ), "green", 0.0f, 0.0f, 500.0f, "Blur radius for green, in pixels" ), "blue", 0.0f, 0.0f, 500.0f, "Blur radius for blue, in pixels" );
	with_number ( with_color ( catalog_add ( "solid_composite", "Solid composite", "Channel", "Puts a flat color behind the layer wherever it is transparent.", solid_composite ), "color", 0x14181D, "Color behind the layer" ), "opacity", 100.0f, 0.0f, 100.0f, "How solid the color is, in percent" );
	with_number ( with_number ( with_number ( catalog_add ( "hue_key", "Hue key", "Keying", "Removes one band of the color wheel, whatever its brightness, and leaves grays alone.", hue_key ), "hue", 120.0f, 0.0f, 360.0f, "Center of the band in degrees; 120 is green, 240 blue" ), "width", 30.0f, 0.1f, 180.0f, "Half-width of the band in degrees" ), "softness", 15.0f, 0.1f, 180.0f, "Soft edge in degrees" );
	with_number ( with_number ( with_number ( catalog_add ( "extract", "Extract", "Keying", "Keeps only a range of brightness and makes everything darker or brighter transparent.", extract ), "black", 10.0f, 0.0f, 100.0f, "Darkest level kept, in percent" ), "white", 100.0f, 0.0f, 100.0f, "Brightest level kept, in percent" ), "softness", 5.0f, 0.0f, 100.0f, "Soft edge in percent" );
	with_number ( with_number ( with_number ( with_number ( catalog_add ( "hue_cycle", "Hue cycle", "Color", "Paints the picture with the color wheel by brightness, and can spin it over time.", hue_cycle ), "cycles", 1.0f, 0.1f, 20.0f, "Trips around the color wheel from black to white" ), "phase", 0.0f, -36000.0f, 36000.0f, "Starting angle in degrees" ), "speed", 0.0f, -20.0f, 20.0f, "Turns per second" ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( catalog_add ( "thermal", "Thermal", "Color", "Maps brightness to a heat-camera palette from deep blue through red to white.", thermal ), "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( with_color ( catalog_add ( "photo_filter", "Photo filter", "Color", "Tints the picture like a colored lens filter while keeping its brightness.", photo_filter ), "color", 0xEC8A00, "Filter color" ), "density", 25.0f, 0.0f, 100.0f, "Strength in percent" );
	with_color ( catalog_add ( "white_balance", "White balance", "Color", "Removes a color cast by making the color you give come out neutral gray.", white_balance ), "neutral", 0xC8C0B0, "A color in the picture that should be gray or white" );
	with_number ( with_number ( with_color ( with_color ( catalog_add ( "split_tone", "Split tone", "Color", "Tints the shadows one color and the highlights another.", split_tone ), "shadows", 0x1E4E79, "Tint for dark areas" ), "highlights", 0xE6A23C, "Tint for bright areas" ), "amount", 50.0f, 0.0f, 100.0f, "Strength in percent" ), "balance", 0.0f, -100.0f, 100.0f, "Shifts the split toward shadows or highlights" );
	with_number ( catalog_add ( "luma_contrast", "Luma contrast", "Color", "Changes contrast in brightness only, so colors keep their hue.", luma_contrast ), "contrast", 30.0f, -100.0f, 100.0f, "Flatter or punchier, -100 to 100" );
	with_number ( with_number ( catalog_add ( "clamp_levels", "Broadcast limits", "Color", "Clips every channel to a safe range so nothing is darker or brighter than allowed.", clamp_levels ), "low", 6.0f, 0.0f, 100.0f, "Darkest level allowed, in percent" ), "high", 92.0f, 0.0f, 100.0f, "Brightest level allowed, in percent" );
	with_number ( with_number ( with_number ( catalog_add ( "gamma_channels", "Channel gamma", "Channel", "Bends the midtones of red, green and blue separately.", gamma_channels ), "red", 1.0f, 0.1f, 5.0f, "Gamma for red; above 1 brightens" ), "green", 1.0f, 0.1f, 5.0f, "Gamma for green" ), "blue", 1.0f, 0.1f, 5.0f, "Gamma for blue" );
	with_number ( with_number ( with_number ( with_number ( catalog_add ( "gain_channels", "Channel gain", "Channel", "Scales red, green and blue separately and adds a lift to all three.", gain_channels ), "red", 100.0f, 0.0f, 400.0f, "Red in percent" ), "green", 100.0f, 0.0f, 400.0f, "Green in percent" ), "blue", 100.0f, 0.0f, 400.0f, "Blue in percent" ), "lift", 0.0f, -100.0f, 100.0f, "Added to every channel, in percent" );
	with_number ( with_number ( with_color ( with_color ( catalog_add ( "threshold_color", "Two-color threshold", "Color", "Turns the picture into two flat colors split at a brightness level.", threshold_color ), "dark", 0x14181D, "Color for dark areas" ), "light", 0xE6C34A, "Color for bright areas" ), "level", 50.0f, 0.0f, 100.0f, "Brightness that splits the two, in percent" ), "softness", 2.0f, 0.0f, 100.0f, "Soft edge in percent" );
}