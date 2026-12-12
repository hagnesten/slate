#include "fx/finals/finals.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::final_mix ( float* pixel, const float tint [ 4 ], float cover ) {
	cover = base::clamp ( cover, 0.0f, 1.0f );

	for ( int32_t c = 0; c < 4; c++ )
		pixel [ c ] = tint [ c ] * cover + pixel [ c ] * ( 1.0f - cover );
}

void fx::final_tint ( const float* color, float out [ 4 ] ) {
	out [ 3 ] = 1.0f;
	color_put ( out, color );
}

void fx::hexagons ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float size = base::most ( values [ 0 ] [ 0 ], 4.0f );
	float thick = values [ 1 ] [ 0 ];
	float tint [ 4 ];

	final_tint ( values [ 2 ], tint );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float tall = size * 1.7320508f;
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float ax = base::absolute ( px - ( base::floor ( px / size ) + 0.5f ) * size );
			float ay = base::absolute ( py - ( base::floor ( py / tall ) + 0.5f ) * tall );
			float bx = base::absolute ( px - base::round ( px / size ) * size );
			float by = base::absolute ( py - base::round ( py / tall ) * tall );
			float first = base::most ( ax, ax * 0.5f + ay * 0.8660254f );
			float second = base::most ( bx, bx * 0.5f + by * 0.8660254f );
			float edge = size * 0.5f - base::least ( first, second );

			final_mix ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, tint, thick * 0.5f - edge + 0.5f );
		}
	}
}

void fx::triangles ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float size = base::most ( values [ 0 ] [ 0 ], 4.0f );
	float first [ 4 ];
	float second [ 4 ];

	final_tint ( values [ 1 ], first );
	final_tint ( values [ 2 ], second );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = ( static_cast < float > ( x ) + 0.5f ) / size;
			float py = ( static_cast < float > ( y ) + 0.5f ) / size;
			float in_x = px - base::floor ( px );
			float in_y = py - base::floor ( py );
			bool flip = ( static_cast < int32_t > ( base::floor ( px ) ) + static_cast < int32_t > ( base::floor ( py ) ) ) & 1;
			bool upper = flip ? in_x + in_y < 1.0f : in_x > in_y;

			final_mix ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, upper ? first : second, 1.0f );
		}
	}
}

void fx::waves ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float size = base::most ( values [ 0 ] [ 0 ], 4.0f );
	float tall = values [ 1 ] [ 0 ];
	float drift = static_cast < float > ( when.time ) * values [ 2 ] [ 0 ];
	float tint [ 4 ];

	final_tint ( values [ 3 ], tint );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float lifted = static_cast < float > ( y ) + base::sine ( ( static_cast < float > ( x ) + drift ) / size * base::pi ) * tall;
			float band = lifted / size;
			float edge = base::absolute ( band - base::floor ( band ) - 0.5f ) * 2.0f;

			final_mix ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, tint, ( 0.5f - edge ) * size * 0.5f + 0.5f );
		}
	}
}

void fx::zigzag ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float size = base::most ( values [ 0 ] [ 0 ], 4.0f );
	float tint [ 4 ];

	final_tint ( values [ 1 ], tint );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float across = ( static_cast < float > ( x ) + 0.5f ) / size;
			float tooth = base::absolute ( across - base::floor ( across ) - 0.5f ) * size;
			float band = ( static_cast < float > ( y ) + tooth ) / size;
			float edge = base::absolute ( band - base::floor ( band ) - 0.5f ) * 2.0f;

			final_mix ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, tint, ( 0.5f - edge ) * size * 0.5f + 0.5f );
		}
	}
}

void fx::nested_squares ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float size = base::most ( values [ 0 ] [ 0 ], 4.0f );
	float grow = static_cast < float > ( when.time ) * values [ 1 ] [ 0 ];
	float tint [ 4 ];

	final_tint ( values [ 2 ], tint );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = base::absolute ( static_cast < float > ( x ) + 0.5f - static_cast < float > ( picture.width ) * 0.5f );
			float dy = base::absolute ( static_cast < float > ( y ) + 0.5f - static_cast < float > ( picture.height ) * 0.5f );
			float band = ( base::most ( dx, dy ) - grow ) / size;
			float edge = base::absolute ( band - base::floor ( band ) - 0.5f ) * 2.0f;

			final_mix ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, tint, ( 0.5f - edge ) * size * 0.5f + 0.5f );
		}
	}
}

void fx::gradient_bars ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float count = base::most ( values [ 0 ] [ 0 ], 2.0f );
	float first [ 4 ];
	float second [ 4 ];

	final_tint ( values [ 1 ], first );
	final_tint ( values [ 2 ], second );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float step = base::floor ( ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( picture.width ) * count ) / ( count - 1.0f );
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			final_mix ( pixel, first, 1.0f );
			final_mix ( pixel, second, step );
		}
	}
}

void fx::noise_bars ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float width = base::most ( values [ 0 ] [ 0 ], 1.0f );
	float amount = values [ 1 ] [ 0 ] / 100.0f;
	uint32_t seed = when.seed + static_cast < uint32_t > ( when.time * static_cast < double > ( values [ 2 ] [ 0 ] ) ) * 19u;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float shade = 1.0f - noise_at ( static_cast < uint32_t > ( static_cast < float > ( x ) / width ), 5u, seed ) * amount;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] *= shade;
		}
	}
}

void fx::scan_sweep ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float tall = static_cast < float > ( picture.height );
	float band = base::most ( values [ 0 ] [ 0 ] / 100.0f * tall, 1.0f );
	float spot = static_cast < float > ( when.time ) * values [ 1 ] [ 0 ] / 100.0f;
	float center = ( spot - base::floor ( spot ) ) * ( tall + band * 2.0f ) - band;
	float power = values [ 2 ] [ 0 ] / 100.0f;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		float away = base::absolute ( static_cast < float > ( y ) + 0.5f - center ) / band;
		float shine = away < 1.0f ? ( 1.0f - away ) * power : 0.0f;

		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::least ( pixel [ c ] + shine * pixel [ 3 ], pixel [ 3 ] );
		}
	}
}

void fx::spotlights ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t count = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 1, 12 );
	float radius = base::most ( values [ 1 ] [ 0 ] / 100.0f * static_cast < float > ( picture.height ), 2.0f );
	float dark = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float pace = static_cast < float > ( when.time ) * values [ 3 ] [ 0 ];

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float lit = 0.0f;
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t i = 0; i < count; i++ ) {
				float phase = static_cast < float > ( i ) * 2.1f;
				float cx = ( 0.5f + 0.4f * base::sine ( pace * 0.7f + phase ) ) * static_cast < float > ( picture.width );
				float cy = ( 0.5f + 0.35f * base::cosine ( pace * 0.5f + phase * 1.7f ) ) * static_cast < float > ( picture.height );
				float dx = static_cast < float > ( x ) + 0.5f - cx;
				float dy = static_cast < float > ( y ) + 0.5f - cy;

				lit = base::most ( lit, base::clamp ( 1.5f - base::root ( dx * dx + dy * dy ) / radius * 1.5f, 0.0f, 1.0f ) );
			}

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] *= 1.0f - dark * ( 1.0f - lit );
		}
	}
}

void fx::bubbles ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t count = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 0, 300 );
	float size = base::most ( values [ 1 ] [ 0 ], 3.0f );
	float rise = static_cast < float > ( when.time ) * values [ 2 ] [ 0 ];
	float tall = static_cast < float > ( picture.height ) + size * 4.0f;
	float tint [ 4 ];

	final_tint ( values [ 3 ], tint );

	for ( int32_t i = 0; i < count; i++ ) {
		uint32_t each = static_cast < uint32_t > ( i );
		float radius = size * ( 0.4f + noise_at ( each, 1u, when.seed ) * 0.8f );
		float lift = noise_at ( each, 2u, when.seed ) * tall + rise * ( 0.6f + noise_at ( each, 3u, when.seed ) * 0.8f );
		float cy = tall - ( lift - base::floor ( lift / tall ) * tall ) - size * 2.0f;
		float cx = noise_at ( each, 4u, when.seed ) * static_cast < float > ( picture.width ) + base::sine ( static_cast < float > ( when.time ) * 1.5f + static_cast < float > ( i ) ) * radius * 0.5f;

		for ( int32_t y = base::most ( static_cast < int32_t > ( cy - radius - 2.0f ), 0 ); y <= base::least ( static_cast < int32_t > ( cy + radius + 2.0f ), picture.height - 1 ); y++ ) {
			for ( int32_t x = base::most ( static_cast < int32_t > ( cx - radius - 2.0f ), 0 ); x <= base::least ( static_cast < int32_t > ( cx + radius + 2.0f ), picture.width - 1 ); x++ ) {
				float dx = static_cast < float > ( x ) + 0.5f - cx;
				float dy = static_cast < float > ( y ) + 0.5f - cy;
				float away = base::root ( dx * dx + dy * dy );

				final_mix ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, tint, base::least ( radius - away + 0.5f, away - radius + 3.0f ) * 0.8f );
			}
		}
	}
}

void fx::meter_bars ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t count = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 1, 200 );
	float pace = static_cast < float > ( when.time ) * values [ 1 ] [ 0 ];
	float wide = static_cast < float > ( picture.width ) / static_cast < float > ( count );
	float tall = static_cast < float > ( picture.height );
	float tint [ 4 ];

	final_tint ( values [ 2 ], tint );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			int32_t bar = base::least ( static_cast < int32_t > ( static_cast < float > ( x ) / wide ), count - 1 );
			float inside = static_cast < float > ( x ) / wide - static_cast < float > ( bar );
			float level = 0.15f + 0.75f * base::absolute ( base::sine ( pace * ( 0.8f + noise_at ( static_cast < uint32_t > ( bar ), 1u, when.seed ) ) + static_cast < float > ( bar ) * 1.3f ) );
			float top = tall * ( 1.0f - level );

			if ( inside > 0.15f && inside < 0.85f )
				final_mix ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, tint, static_cast < float > ( y ) + 0.5f - top + 0.5f );
		}
	}
}

void fx::dot_wave ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float size = base::most ( values [ 0 ] [ 0 ], 4.0f );
	float pace = static_cast < float > ( when.time ) * values [ 1 ] [ 0 ];
	float tint [ 4 ];

	final_tint ( values [ 2 ], tint );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float column = base::floor ( static_cast < float > ( x ) / size );
			float row = base::floor ( static_cast < float > ( y ) / size );
			float dx = static_cast < float > ( x ) + 0.5f - ( column + 0.5f ) * size;
			float dy = static_cast < float > ( y ) + 0.5f - ( row + 0.5f ) * size;
			float radius = size * ( 0.12f + 0.3f * ( 0.5f + 0.5f * base::sine ( ( column + row ) * 0.5f - pace ) ) );

			final_mix ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, tint, radius - base::root ( dx * dx + dy * dy ) + 0.5f );
		}
	}
}

void fx::plus_grid ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float size = base::most ( values [ 0 ] [ 0 ], 6.0f );
	float arm = size * base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.02f, 0.5f );
	float thick = base::most ( values [ 2 ] [ 0 ], 0.5f );
	float tint [ 4 ];

	final_tint ( values [ 3 ], tint );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = base::absolute ( static_cast < float > ( x ) + 0.5f - ( base::floor ( static_cast < float > ( x ) / size ) + 0.5f ) * size );
			float dy = base::absolute ( static_cast < float > ( y ) + 0.5f - ( base::floor ( static_cast < float > ( y ) / size ) + 0.5f ) * size );
			float across = base::least ( arm - dx, thick * 0.5f - dy );
			float down = base::least ( arm - dy, thick * 0.5f - dx );

			final_mix ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, tint, base::most ( across, down ) + 0.5f );
		}
	}
}

void fx::pinch ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float cx = values [ 0 ] [ 0 ] / 100.0f * static_cast < float > ( picture.width );
	float cy = values [ 0 ] [ 1 ] / 100.0f * static_cast < float > ( picture.height );
	float radius = base::most ( values [ 1 ] [ 0 ] / 100.0f * static_cast < float > ( picture.height ), 2.0f );
	float amount = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, -1.0f, 1.0f );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float away = base::root ( dx * dx + dy * dy ) / radius;

			if ( away >= 1.0f )
				continue;

			float pull = 1.0f + amount * ( 1.0f - away ) * ( 1.0f - away ) * 1.5f;

			draw::canvas_sample ( source, cx + dx * pull, cy + dy * pull, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::rotate_tiles ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float size = base::most ( values [ 0 ] [ 0 ], 8.0f );
	float angle = values [ 1 ] [ 0 ] * base::pi / 180.0f;
	float turn_x = base::cosine ( angle );
	float turn_y = base::sine ( angle );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float mx = ( base::floor ( static_cast < float > ( x ) / size ) + 0.5f ) * size;
			float my = ( base::floor ( static_cast < float > ( y ) / size ) + 0.5f ) * size;
			float dx = static_cast < float > ( x ) + 0.5f - mx;
			float dy = static_cast < float > ( y ) + 0.5f - my;

			draw::canvas_sample ( source, base::clamp ( mx + dx * turn_x + dy * turn_y, 0.5f, static_cast < float > ( picture.width ) - 0.5f ), base::clamp ( my - dx * turn_y + dy * turn_x, 0.5f, static_cast < float > ( picture.height ) - 0.5f ), picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::slices ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float tall = base::most ( values [ 0 ] [ 0 ], 2.0f );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		float push = static_cast < int32_t > ( static_cast < float > ( y ) / tall ) & 1 ? values [ 1 ] [ 0 ] : -values [ 1 ] [ 0 ];

		for ( int32_t x = 0; x < picture.width; x++ )
			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f - push, static_cast < float > ( y ) + 0.5f, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
	}
}

void fx::wobble ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float size = base::most ( values [ 1 ] [ 0 ], 4.0f );
	float pace = static_cast < float > ( when.time ) * values [ 2 ] [ 0 ];

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		float push = base::sine ( static_cast < float > ( y ) / size * base::pi * 2.0f + pace ) * values [ 0 ] [ 0 ];

		for ( int32_t x = 0; x < picture.width; x++ )
			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f - push, static_cast < float > ( y ) + 0.5f, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
	}
}

void fx::gradient_overlay ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 2 ] [ 0 ] / 100.0f;
	float angle = values [ 3 ] [ 0 ] * base::pi / 180.0f;
	float across = base::cosine ( angle );
	float down = base::sine ( angle );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float rgb [ 3 ];

			if ( !color_get ( pixel, rgb ) )
				continue;

			float u = ( static_cast < float > ( x ) / static_cast < float > ( picture.width ) - 0.5f ) * across + ( static_cast < float > ( y ) / static_cast < float > ( picture.height ) - 0.5f ) * down + 0.5f;

			u = base::clamp ( u, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				rgb [ c ] = base::clamp ( rgb [ c ] + ( values [ 0 ] [ c ] + ( values [ 1 ] [ c ] - values [ 0 ] [ c ] ) * u - rgb [ c ] ) * amount, 0.0f, 1.0f );

			color_put ( pixel, rgb );
		}
	}
}

void fx::flash ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float tint [ 4 ];

	final_tint ( values [ 1 ], tint );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] += ( tint [ c ] * pixel [ 3 ] - pixel [ c ] ) * amount;
	}
}

void fx::show_channel ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t which = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 0, 3 );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float seen = which == 3 ? pixel [ 3 ] : pixel [ which ];

		if ( which == 3 )
			pixel [ 3 ] = 1.0f;

		pixel [ 0 ] = pixel [ 1 ] = pixel [ 2 ] = seen;
	}
}

void fx::level_bands ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float count = base::most ( values [ 0 ] [ 0 ], 2.0f );
	float tint [ 4 ];

	final_tint ( values [ 1 ], tint );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			const float* here = source.rgba.data ( ) + ( y * picture.width + x ) * 4;
			const float* right = source.rgba.data ( ) + ( y * picture.width + base::least ( x + 1, picture.width - 1 ) ) * 4;
			const float* below = source.rgba.data ( ) + ( base::least ( y + 1, picture.height - 1 ) * picture.width + x ) * 4;
			float a = base::floor ( ( here [ 0 ] * 0.2126f + here [ 1 ] * 0.7152f + here [ 2 ] * 0.0722f ) * count );
			float b = base::floor ( ( right [ 0 ] * 0.2126f + right [ 1 ] * 0.7152f + right [ 2 ] * 0.0722f ) * count );
			float c = base::floor ( ( below [ 0 ] * 0.2126f + below [ 1 ] * 0.7152f + below [ 2 ] * 0.0722f ) * count );

			if ( a != b || a != c )
				final_mix ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, tint, here [ 3 ] );
		}
	}
}

void fx::led_dots ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float size = base::most ( values [ 0 ] [ 0 ], 3.0f );
	float fill = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.1f, 1.0f );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float mx = ( base::floor ( static_cast < float > ( x ) / size ) + 0.5f ) * size;
			float my = ( base::floor ( static_cast < float > ( y ) / size ) + 0.5f ) * size;
			float dx = static_cast < float > ( x ) + 0.5f - mx;
			float dy = static_cast < float > ( y ) + 0.5f - my;
			float seen [ 4 ];
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float dot = base::clamp ( size * 0.5f * fill - base::root ( dx * dx + dy * dy ) + 0.5f, 0.0f, 1.0f );

			draw::canvas_sample ( source, base::least ( mx, static_cast < float > ( picture.width ) - 0.5f ), base::least ( my, static_cast < float > ( picture.height ) - 0.5f ), seen );

			for ( int32_t c = 0; c < 3; c++ )
				out [ c ] = seen [ c ] * dot;

			out [ 3 ] = seen [ 3 ];
		}
	}
}

void fx::block_shimmer ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float size = base::most ( values [ 0 ] [ 0 ], 2.0f );
	float amount = values [ 1 ] [ 0 ] / 100.0f;
	uint32_t seed = when.seed + static_cast < uint32_t > ( when.time * static_cast < double > ( values [ 2 ] [ 0 ] ) ) * 23u;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float shade = 1.0f + ( noise_at ( static_cast < uint32_t > ( static_cast < float > ( x ) / size ), static_cast < uint32_t > ( static_cast < float > ( y ) / size ), seed ) - 0.5f ) * 2.0f * amount;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::clamp ( pixel [ c ] * shade, 0.0f, pixel [ 3 ] );
		}
	}
}

void fx::finals_add ( ) {
	with_color ( with_number ( with_number ( catalog_add ( "hexagons", "Hexagons", "Generate", "A honeycomb of outlined hexagons.", hexagons ), "size", 80.0f, 4.0f, 2000.0f, "Width of a cell in pixels" ), "thickness", 3.0f, 0.5f, 400.0f, "Line thickness in pixels" ), "color", 0xE6C34A, "Line color" );
	with_color ( with_color ( with_number ( catalog_add ( "triangles", "Triangles", "Generate", "A field of triangles in two colors.", triangles ), "size", 120.0f, 4.0f, 2000.0f, "Size of a square of two triangles, in pixels" ), "first", 0x14181D, "First color" ), "second", 0x3A4048, "Second color" );
	with_color ( with_number ( with_number ( with_number ( catalog_add ( "waves", "Wave bands", "Generate", "Rippling bands of color that can drift sideways.", waves ), "size", 90.0f, 4.0f, 2000.0f, "Width of a band in pixels" ), "height", 24.0f, 0.0f, 1000.0f, "Height of the ripple in pixels" ), "speed", 60.0f, -5000.0f, 5000.0f, "Drift in pixels per second" ), "color", 0xE6C34A, "Band color" );
	with_color ( with_number ( catalog_add ( "zigzag", "Zigzag", "Generate", "Chevron stripes across the frame.", zigzag ), "size", 80.0f, 4.0f, 2000.0f, "Size of a chevron in pixels" ), "color", 0xE6C34A, "Stripe color" );
	with_color ( with_number ( with_number ( catalog_add ( "nested_squares", "Nested squares", "Generate", "Square rings spreading out from the middle.", nested_squares ), "size", 70.0f, 4.0f, 2000.0f, "Width of a ring in pixels" ), "speed", 40.0f, -5000.0f, 5000.0f, "How fast the rings grow, in pixels per second" ), "color", 0xE6C34A, "Ring color" );
	with_color ( with_color ( with_number ( catalog_add ( "gradient_bars", "Stepped bars", "Generate", "Upright bars stepping from one color to another.", gradient_bars ), "count", 8.0f, 2.0f, 256.0f, "Number of bars" ), "first", 0x14181D, "Color of the first bar" ), "second", 0xE6C34A, "Color of the last bar" );
	with_number ( with_number ( with_number ( catalog_add ( "noise_bars", "Flicker bars", "Stylize", "Darkens random upright bars, like an old projector.", noise_bars ), "width", 30.0f, 1.0f, 2000.0f, "Bar width in pixels" ), "amount", 30.0f, 0.0f, 100.0f, "How dark a bar can get, in percent" ), "speed", 12.0f, 0.0f, 120.0f, "Changes per second; 0 holds still" );
	with_number ( with_number ( with_number ( catalog_add ( "scan_sweep", "Scan sweep", "Stylize", "A bright band that travels down the picture again and again.", scan_sweep ), "height", 12.0f, 0.5f, 100.0f, "Height of the band in percent of the frame" ), "speed", 40.0f, -1000.0f, 1000.0f, "Sweeps per second, in hundredths" ), "strength", 35.0f, 0.0f, 100.0f, "Brightness in percent" );
	with_number ( with_number ( with_number ( with_number ( catalog_add ( "spotlights", "Spotlights", "Stylize", "Darkens the picture except under roaming pools of light.", spotlights ), "count", 3.0f, 1.0f, 12.0f, "Number of lights" ), "size", 30.0f, 1.0f, 200.0f, "Size of each pool in percent of the height" ), "darkness", 80.0f, 0.0f, 100.0f, "How dark the rest gets, in percent" ), "speed", 1.0f, 0.0f, 20.0f, "How fast the lights roam" );
	with_color ( with_number ( with_number ( with_number ( catalog_add ( "bubbles", "Bubbles", "Generate", "Outlined bubbles rising through the picture.", bubbles ), "count", 60.0f, 0.0f, 300.0f, "Number of bubbles" ), "size", 40.0f, 3.0f, 1000.0f, "Size of a typical bubble in pixels" ), "speed", 120.0f, 0.0f, 5000.0f, "Rise speed in pixels per second" ), "color", 0xFFFFFF, "Bubble color" );
	with_color ( with_number ( with_number ( catalog_add ( "meter_bars", "Meter bars", "Generate", "A row of bars bouncing like a sound meter.", meter_bars ), "count", 24.0f, 1.0f, 200.0f, "Number of bars" ), "speed", 4.0f, 0.0f, 60.0f, "How fast they bounce" ), "color", 0xE6C34A, "Bar color" );
	with_color ( with_number ( with_number ( catalog_add ( "dot_wave", "Dot wave", "Generate", "A grid of dots that swell and shrink in a passing wave.", dot_wave ), "size", 60.0f, 4.0f, 2000.0f, "Spacing of the dots in pixels" ), "speed", 3.0f, -60.0f, 60.0f, "How fast the wave passes" ), "color", 0xE6C34A, "Dot color" );
	with_color ( with_number ( with_number ( with_number ( catalog_add ( "plus_grid", "Plus grid", "Generate", "A grid of small plus signs, a common design backdrop.", plus_grid ), "size", 90.0f, 6.0f, 2000.0f, "Spacing in pixels" ), "arm", 16.0f, 2.0f, 50.0f, "Length of each arm, in percent of the spacing" ), "thickness", 3.0f, 0.5f, 400.0f, "Line thickness in pixels" ), "color", 0x5A626C, "Color of the signs" );
	with_number ( with_number ( with_point ( catalog_add ( "pinch", "Pinch", "Distort", "Pulls the picture in toward a point, or pushes it out.", pinch ), "center", 50.0f, 50.0f, "Center of the pinch, in percent" ), "radius", 45.0f, 1.0f, 400.0f, "Size of the area, in percent of the height" ), "amount", 60.0f, -100.0f, 100.0f, "Positive pinches in, negative pushes out" );
	with_number ( with_number ( catalog_add ( "rotate_tiles", "Turned tiles", "Distort", "Cuts the picture into squares and turns each one in place.", rotate_tiles ), "size", 120.0f, 8.0f, 4000.0f, "Tile size in pixels" ), "angle", 20.0f, -3600.0f, 3600.0f, "How far each tile turns, in degrees" );
	with_number ( with_number ( catalog_add ( "slices", "Slices", "Distort", "Cuts the picture into level strips and slides alternate ones opposite ways.", slices ), "height", 40.0f, 2.0f, 4000.0f, "Strip height in pixels" ), "amount", 30.0f, -4000.0f, 4000.0f, "How far the strips slide, in pixels" );
	with_number ( with_number ( with_number ( catalog_add ( "wobble", "Wobble", "Distort", "Sways the picture side to side in a rolling wave, like heat haze or a flag.", wobble ), "amount", 12.0f, 0.0f, 1000.0f, "Furthest sway in pixels" ), "size", 240.0f, 4.0f, 8000.0f, "Length of one wave in pixels" ), "speed", 3.0f, -60.0f, 60.0f, "How fast the wave rolls" );
	with_number ( with_number ( with_color ( with_color ( catalog_add ( "gradient_overlay", "Gradient overlay", "Color", "Washes a two-color gradient over the picture.", gradient_overlay ), "first", 0x1F4E79, "Color at the start" ), "second", 0xE6C34A, "Color at the end" ), "amount", 40.0f, 0.0f, 100.0f, "Strength in percent" ), "angle", 90.0f, -3600.0f, 3600.0f, "Direction of the gradient in degrees" );
	with_color ( with_number ( catalog_add ( "flash", "Flash", "Color", "Fades the picture toward a flat color; keyframe it for a flash or a dip.", flash ), "amount", 50.0f, 0.0f, 100.0f, "How far toward the color, in percent" ), "color", 0xFFFFFF, "Color of the flash" );
	with_number ( catalog_add ( "show_channel", "Show channel", "Channel", "Shows one channel of the picture as gray, to inspect it.", show_channel ), "channel", 0.0f, 0.0f, 3.0f, "0 red, 1 green, 2 blue, 3 alpha" );
	with_color ( with_number ( catalog_add ( "level_bands", "Contour lines", "Stylize", "Draws a line wherever the brightness crosses a step, like a height map.", level_bands ), "steps", 8.0f, 2.0f, 128.0f, "Number of brightness steps" ), "color", 0x14181D, "Line color" );
	with_number ( with_number ( catalog_add ( "led_dots", "LED wall", "Stylize", "Rebuilds the picture from round lamps on black, like a stadium screen.", led_dots ), "size", 14.0f, 3.0f, 400.0f, "Spacing of the lamps in pixels" ), "fill", 80.0f, 10.0f, 100.0f, "Size of each lamp, in percent of the spacing" );
	with_number ( with_number ( with_number ( catalog_add ( "block_shimmer", "Block shimmer", "Stylize", "Makes random blocks of the picture lighter and darker, changing over time.", block_shimmer ), "size", 60.0f, 2.0f, 2000.0f, "Block size in pixels" ), "amount", 25.0f, 0.0f, 100.0f, "Strength in percent" ), "speed", 8.0f, 0.0f, 120.0f, "Changes per second; 0 holds still" );
}