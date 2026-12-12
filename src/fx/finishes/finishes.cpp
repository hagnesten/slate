#include "fx/finishes/finishes.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::zoom_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float cx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float amount = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	const int32_t steps = 20;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float sum [ 4 ] = { };

			for ( int32_t i = 0; i < steps; i++ ) {
				float along = static_cast < float > ( i ) / static_cast < float > ( steps ) * amount;
				float one [ 4 ];

				draw::canvas_sample ( source, px + ( cx - px ) * along, py + ( cy - py ) * along, one );

				for ( int32_t c = 0; c < 4; c++ )
					sum [ c ] += one [ c ];
			}

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] = sum [ c ] / static_cast < float > ( steps );
		}
	}
}

void fx::spin_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float cx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float sweep = values [ 1 ] [ 0 ] * base::pi / 180.0f;
	const int32_t steps = 20;
	float turn_x [ 20 ];
	float turn_y [ 20 ];

	for ( int32_t i = 0; i < steps; i++ ) {
		float angle = ( static_cast < float > ( i ) / static_cast < float > ( steps - 1 ) - 0.5f ) * sweep;

		turn_x [ i ] = base::cosine ( angle );
		turn_y [ i ] = base::sine ( angle );
	}

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float sum [ 4 ] = { };

			for ( int32_t i = 0; i < steps; i++ ) {
				float one [ 4 ];

				draw::canvas_sample ( source, cx + dx * turn_x [ i ] - dy * turn_y [ i ], cy + dx * turn_y [ i ] + dy * turn_x [ i ], one );

				for ( int32_t c = 0; c < 4; c++ )
					sum [ c ] += one [ c ];
			}

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] = sum [ c ] / static_cast < float > ( steps );
		}
	}
}

void fx::unsharp_mask ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas soft;
	float amount = values [ 0 ] [ 0 ] / 100.0f;
	float limit = values [ 2 ] [ 0 ] / 100.0f;

	copy_canvas ( picture, soft );
	blur_canvas ( soft, values [ 1 ] [ 0 ], values [ 1 ] [ 0 ] );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;

		for ( int32_t c = 0; c < 3; c++ ) {
			float edge = pixel [ c ] - soft.rgba [ i * 4 + c ];

			if ( base::absolute ( edge ) >= limit )
				pixel [ c ] = base::clamp ( pixel [ c ] + edge * amount, 0.0f, pixel [ 3 ] );
		}
	}
}

void fx::tilt_shift ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas soft;
	float middle = values [ 0 ] [ 0 ] / 100.0f;
	float sharp = base::most ( values [ 1 ] [ 0 ] / 200.0f, 0.001f );

	copy_canvas ( picture, soft );
	blur_canvas ( soft, values [ 2 ] [ 0 ], values [ 2 ] [ 0 ] );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		float away = base::absolute ( ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( picture.height ) - middle );
		float weight = base::clamp ( ( away - sharp ) / sharp, 0.0f, 1.0f );

		for ( int32_t i = y * picture.width * 4; i < ( y + 1 ) * picture.width * 4; i++ )
			picture.rgba [ i ] = base::mix ( picture.rgba [ i ], soft.rgba [ i ], weight );
	}
}

void fx::median ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	int32_t reach = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 1, 4 );
	float found [ 81 ];

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			for ( int32_t c = 0; c < 4; c++ ) {
				int32_t count = 0;

				for ( int32_t v = -reach; v <= reach; v++ )
					for ( int32_t h = -reach; h <= reach; h++ ) {
						int32_t from_x = base::clamp ( x + h, 0, picture.width - 1 );
						int32_t from_y = base::clamp ( y + v, 0, picture.height - 1 );
						float value = source.rgba [ ( from_y * picture.width + from_x ) * 4 + c ];
						int32_t at = count++;

						for ( ; at > 0 && found [ at - 1 ] > value; at-- )
							found [ at ] = found [ at - 1 ];

						found [ at ] = value;
					}

				picture.rgba [ ( y * picture.width + x ) * 4 + c ] = found [ count / 2 ];
			}

			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::least ( pixel [ c ], pixel [ 3 ] );
		}
	}
}

void fx::high_pass ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas soft;

	copy_canvas ( picture, soft );
	blur_canvas ( soft, values [ 0 ] [ 0 ], values [ 0 ] [ 0 ] );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float wide [ 3 ];

		if ( !color_get ( pixel, rgb ) || !color_get ( soft.rgba.data ( ) + i * 4, wide ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( 0.5f + rgb [ c ] - wide [ c ], 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::dither ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	const float order [ 16 ] = { 0.0f, 8.0f, 2.0f, 10.0f, 12.0f, 4.0f, 14.0f, 6.0f, 3.0f, 11.0f, 1.0f, 9.0f, 15.0f, 7.0f, 13.0f, 5.0f };
	float steps = base::clamp ( base::round ( values [ 0 ] [ 0 ] ), 2.0f, 64.0f ) - 1.0f;
	int32_t cell = base::clamp ( static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), 1, 64 );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float rgb [ 3 ];

			if ( !color_get ( pixel, rgb ) )
				continue;

			float nudge = ( order [ ( ( y / cell ) & 3 ) * 4 + ( ( x / cell ) & 3 ) ] + 0.5f ) / 16.0f;

			for ( int32_t c = 0; c < 3; c++ )
				rgb [ c ] = base::clamp ( base::floor ( rgb [ c ] * steps + nudge ) / steps, 0.0f, 1.0f );

			color_put ( pixel, rgb );
		}
	}
}

void fx::long_shadow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float angle = values [ 2 ] [ 0 ] * base::pi / 180.0f;
	float step_x = base::cosine ( angle );
	float step_y = base::sine ( angle );
	int32_t length = base::clamp ( static_cast < int32_t > ( values [ 3 ] [ 0 ] + 0.5f ), 0, 4000 );
	float strength = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float tone [ 3 ] = { linear ( values [ 0 ] [ 0 ] ), linear ( values [ 0 ] [ 1 ] ), linear ( values [ 0 ] [ 2 ] ) };

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float cast = 0.0f;

			if ( pixel [ 3 ] >= 1.0f )
				continue;

			for ( int32_t i = 1; i <= length && cast < 1.0f; i++ ) {
				int32_t from_x = x - static_cast < int32_t > ( base::round ( step_x * static_cast < float > ( i ) ) );
				int32_t from_y = y - static_cast < int32_t > ( base::round ( step_y * static_cast < float > ( i ) ) );

				if ( from_x < 0 || from_y < 0 || from_x >= picture.width || from_y >= picture.height )
					break;

				cast = base::most ( cast, source.rgba [ ( from_y * picture.width + from_x ) * 4 + 3 ] );
			}

			float under = cast * strength * ( 1.0f - pixel [ 3 ] );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] += tone [ c ] * under;

			pixel [ 3 ] += under;
		}
	}
}

void fx::inner_shadow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas shade;
	float angle = values [ 2 ] [ 0 ] * base::pi / 180.0f;
	int32_t shift_x = static_cast < int32_t > ( base::round ( base::cosine ( angle ) * values [ 3 ] [ 0 ] ) );
	int32_t shift_y = static_cast < int32_t > ( base::round ( base::sine ( angle ) * values [ 3 ] [ 0 ] ) );
	float strength = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	draw::canvas_size ( shade, picture.width, picture.height );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			int32_t from_x = x - shift_x;
			int32_t from_y = y - shift_y;
			bool inside = from_x >= 0 && from_y >= 0 && from_x < picture.width && from_y < picture.height;
			float* made = shade.rgba.data ( ) + ( y * picture.width + x ) * 4;

			made [ 0 ] = 0.0f;
			made [ 1 ] = 0.0f;
			made [ 2 ] = 0.0f;
			made [ 3 ] = inside ? 1.0f - picture.rgba [ ( from_y * picture.width + from_x ) * 4 + 3 ] : 1.0f;
		}
	}

	blur_canvas ( shade, values [ 4 ] [ 0 ], values [ 4 ] [ 0 ] );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float dark = base::clamp ( shade.rgba [ i * 4 + 3 ], 0.0f, 1.0f ) * strength;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = base::mix ( pixel [ c ], linear ( values [ 0 ] [ c ] ) * pixel [ 3 ], dark );
	}
}

void fx::bevel ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas soft;
	float angle = values [ 1 ] [ 0 ] * base::pi / 180.0f;
	float light_x = base::cosine ( angle );
	float light_y = base::sine ( angle );
	float depth = base::most ( values [ 0 ] [ 0 ], 1.0f );
	float strength = values [ 2 ] [ 0 ] / 100.0f;

	copy_canvas ( picture, soft );
	blur_canvas ( soft, depth, depth );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float left = soft.rgba [ ( y * picture.width + base::most ( x - 1, 0 ) ) * 4 + 3 ];
			float right = soft.rgba [ ( y * picture.width + base::least ( x + 1, picture.width - 1 ) ) * 4 + 3 ];
			float above = soft.rgba [ ( base::most ( y - 1, 0 ) * picture.width + x ) * 4 + 3 ];
			float below = soft.rgba [ ( base::least ( y + 1, picture.height - 1 ) * picture.width + x ) * 4 + 3 ];
			float lit = ( ( left - right ) * light_x + ( above - below ) * light_y ) * depth * strength;

			for ( int32_t c = 0; c < 3 && pixel [ 3 ] > 0.0f; c++ )
				pixel [ c ] = lit >= 0.0f ? base::mix ( pixel [ c ], pixel [ 3 ], base::least ( lit, 1.0f ) ) : pixel [ c ] * ( 1.0f - base::least ( -lit, 1.0f ) );
		}
	}
}

void fx::cartoon ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float steps = base::clamp ( base::round ( values [ 0 ] [ 0 ] ), 2.0f, 64.0f ) - 1.0f;
	float lines = values [ 1 ] [ 0 ] / 100.0f * 4.0f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float rgb [ 3 ];
			float around [ 4 ] = { };

			if ( !color_get ( pixel, rgb ) )
				continue;

			for ( int32_t k = 0; k < 4; k++ ) {
				int32_t from_x = base::clamp ( x + ( k == 0 ? -1 : k == 1 ? 1 : 0 ), 0, picture.width - 1 );
				int32_t from_y = base::clamp ( y + ( k == 2 ? -1 : k == 3 ? 1 : 0 ), 0, picture.height - 1 );
				float beside [ 3 ];

				around [ k ] = color_get ( source.rgba.data ( ) + ( from_y * picture.width + from_x ) * 4, beside ) ? luma_of ( beside ) : luma_of ( rgb );
			}

			float edge = base::clamp ( ( base::absolute ( around [ 0 ] - around [ 1 ] ) + base::absolute ( around [ 2 ] - around [ 3 ] ) ) * lines, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				rgb [ c ] = base::clamp ( base::floor ( rgb [ c ] * steps + 0.5f ) / steps, 0.0f, 1.0f ) * ( 1.0f - edge );

			color_put ( pixel, rgb );
		}
	}
}

void fx::strobe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float beats = static_cast < float > ( when.time ) * base::most ( values [ 0 ] [ 0 ], 0.0f );
	bool off = beats - base::floor ( beats ) >= base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float amount = base::clamp ( values [ 3 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	bool hide = values [ 4 ] [ 0 ] >= 0.5f;

	if ( !off )
		return;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = hide ? pixel [ c ] * ( 1.0f - amount ) : base::mix ( pixel [ c ], linear ( values [ 2 ] [ c ] ) * pixel [ 3 ], amount );

		if ( hide )
			pixel [ 3 ] *= 1.0f - amount;
	}
}

void fx::roughen_edges ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas soft;
	float border = base::most ( values [ 0 ] [ 0 ], 1.0f );
	float size = base::most ( values [ 1 ] [ 0 ], 1.0f );
	float depth = values [ 2 ] [ 0 ] / 360.0f + static_cast < float > ( when.time ) * values [ 3 ] [ 0 ];

	copy_canvas ( picture, soft );
	blur_canvas ( soft, border, border );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			if ( pixel [ 3 ] <= 0.0f )
				continue;

			float rough = noise_layers ( ( static_cast < float > ( x ) + 0.5f ) / size, ( static_cast < float > ( y ) + 0.5f ) / size, depth, 3, 43u );
			float keep = base::clamp ( ( soft.rgba [ ( y * picture.width + x ) * 4 + 3 ] - 0.25f - rough * 0.5f ) * 8.0f + 0.5f, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] *= keep;
		}
	}
}

void fx::finishes_add ( ) {
	with_number ( with_point ( catalog_add ( "zoom_blur", "Zoom blur", "Blur", "Streaks the picture toward a point, like zooming during the exposure.", zoom_blur ), "center", 50.0f, 50.0f, "Point the streaks aim at, in percent of width and height" ), "amount", 20.0f, 0.0f, 100.0f, "Streak length in percent of the distance to the center" );
	with_number ( with_point ( catalog_add ( "spin_blur", "Spin blur", "Blur", "Smears the picture around a point, like a spinning wheel.", spin_blur ), "center", 50.0f, 50.0f, "Point to spin around, in percent of width and height" ), "angle", 10.0f, 0.0f, 360.0f, "Sweep in degrees" );
	with_number ( with_number ( with_number ( catalog_add ( "unsharp_mask", "Unsharp mask", "Blur", "Sharpens by boosting the difference from a blurred copy, with a threshold to spare flat areas.", unsharp_mask ), "amount", 100.0f, 0.0f, 500.0f, "Strength in percent" ), "radius", 3.0f, 0.5f, 250.0f, "Size of the detail to sharpen, in pixels" ), "threshold", 0.0f, 0.0f, 100.0f, "Smallest difference that gets sharpened, in percent" );
	with_number ( with_number ( with_number ( catalog_add ( "tilt_shift", "Tilt shift", "Blur", "Keeps a horizontal band sharp and blurs above and below it, for a miniature look.", tilt_shift ), "center", 50.0f, 0.0f, 100.0f, "Height of the sharp band, in percent from the top" ), "width", 30.0f, 0.0f, 100.0f, "Thickness of the sharp band, in percent of the height" ), "blur", 16.0f, 0.0f, 500.0f, "Blur radius outside the band, in pixels" );
	with_number ( catalog_add ( "median", "Median", "Blur", "Replaces each pixel with the middle value of its neighbors, which removes specks and keeps edges.", median ), "radius", 1.0f, 1.0f, 4.0f, "Neighborhood size in pixels" );
	with_number ( catalog_add ( "high_pass", "High pass", "Blur", "Keeps only fine detail on a gray base, for sharpening with a blend mode.", high_pass ), "radius", 6.0f, 0.5f, 250.0f, "Size of the detail to keep, in pixels" );
	with_number ( with_number ( catalog_add ( "dither", "Dither", "Stylize", "Reduces the picture to a few tones using an ordered dot pattern, like old screens and print.", dither ), "levels", 2.0f, 2.0f, 64.0f, "Tones per channel" ), "size", 1.0f, 1.0f, 64.0f, "Size of one pattern dot in pixels" );
	with_number ( with_number ( with_number ( with_color ( catalog_add ( "long_shadow", "Long shadow", "Stylize", "Casts a long, hard-edged shadow from the layer in one direction.", long_shadow ), "color", 0x000000, "Shadow color" ), "opacity", 40.0f, 0.0f, 100.0f, "Strength in percent" ), "angle", 45.0f, -3600.0f, 3600.0f, "Direction in degrees" ), "length", 120.0f, 0.0f, 4000.0f, "Shadow length in pixels" );
	with_number ( with_number ( with_number ( with_number ( with_color ( catalog_add ( "inner_shadow", "Inner shadow", "Stylize", "Shades the inside edge of the layer, as if it were cut out of the surface.", inner_shadow ), "color", 0x000000, "Shadow color" ), "opacity", 60.0f, 0.0f, 100.0f, "Strength in percent" ), "angle", 45.0f, -3600.0f, 3600.0f, "Direction in degrees" ), "distance", 6.0f, 0.0f, 1000.0f, "Offset in pixels" ), "softness", 8.0f, 0.0f, 500.0f, "Blur radius in pixels" );
	with_number ( with_number ( with_number ( catalog_add ( "bevel", "Bevel", "Stylize", "Lights one side of the layer's edge and shades the other, so it looks raised.", bevel ), "depth", 4.0f, 1.0f, 200.0f, "Width of the beveled edge in pixels" ), "angle", 225.0f, -3600.0f, 3600.0f, "Direction the light comes from, in degrees" ), "strength", 60.0f, 0.0f, 400.0f, "Strength in percent" );
	with_number ( with_number ( catalog_add ( "cartoon", "Cartoon", "Stylize", "Flattens colors into steps and draws dark lines along the edges.", cartoon ), "levels", 5.0f, 2.0f, 64.0f, "Color steps per channel" ), "edges", 60.0f, 0.0f, 400.0f, "Line strength in percent" );

	kind& blink = catalog_add ( "strobe", "Strobe", "Stylize", "Flashes the layer to a color, or blinks it off, at a steady rate.", strobe );

	with_number ( blink, "rate", 4.0f, 0.0f, 120.0f, "Flashes per second" );
	with_number ( blink, "duty", 50.0f, 0.0f, 100.0f, "Percent of each cycle the layer looks normal" );
	with_color ( blink, "color", 0xFFFFFF, "Flash color" );
	with_number ( blink, "amount", 100.0f, 0.0f, 100.0f, "Strength of the flash in percent" );
	with_number ( blink, "hide", 0.0f, 0.0f, 1.0f, "1 makes the layer transparent instead of flashing a color" );
	with_number ( with_number ( with_number ( with_number ( catalog_add ( "roughen_edges", "Roughen edges", "Stylize", "Eats into the edge of the layer with noise, for torn, worn or organic outlines.", roughen_edges ), "border", 8.0f, 1.0f, 500.0f, "How deep the roughness reaches, in pixels" ), "size", 12.0f, 1.0f, 2000.0f, "Size of the bumps in pixels" ), "evolution", 0.0f, -36000.0f, 36000.0f, "Shape of the noise, in degrees" ), "speed", 0.0f, 0.0f, 20.0f, "How fast the edge moves on its own" );
}