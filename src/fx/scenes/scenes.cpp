#include "fx/scenes/scenes.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::vhs ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float bleed = values [ 0 ] [ 0 ];
	float wobble = values [ 1 ] [ 0 ];
	float grain = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	uint32_t tick = static_cast < uint32_t > ( static_cast < int32_t > ( when.time * 30.0 ) );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		float slip = ( noise_smooth ( static_cast < float > ( y ) / 24.0f, static_cast < float > ( tick ) * 0.37f, 0.0f, 77u ) - 0.5f ) * 2.0f * wobble;
		float fuzz = 1.0f - grain * 0.35f * noise_at ( 0u, static_cast < uint32_t > ( y ), tick );

		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float px = static_cast < float > ( x ) + 0.5f + slip;
			float py = static_cast < float > ( y ) + 0.5f;
			float red [ 4 ];
			float blue [ 4 ];

			draw::canvas_sample ( source, px, py, pixel );
			draw::canvas_sample ( source, px - bleed, py, red );
			draw::canvas_sample ( source, px + bleed, py, blue );
			pixel [ 3 ] = base::most ( pixel [ 3 ], base::most ( red [ 3 ], blue [ 3 ] ) );
			pixel [ 0 ] = red [ 0 ] * fuzz;
			pixel [ 1 ] *= fuzz;
			pixel [ 2 ] = blue [ 2 ] * fuzz;
		}
	}
}

void fx::crt ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float curve = values [ 0 ] [ 0 ] / 100.0f * 0.25f;
	float lines = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float shade = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float cx = static_cast < float > ( picture.width ) * 0.5f;
	float cy = static_cast < float > ( picture.height ) * 0.5f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		float dim = 1.0f - lines * ( y % 3 == 2 ? 0.55f : 0.0f );

		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float dx = ( static_cast < float > ( x ) + 0.5f - cx ) / cx;
			float dy = ( static_cast < float > ( y ) + 0.5f - cy ) / cy;
			float far = dx * dx + dy * dy;
			float scale = 1.0f + curve * far;
			float light = dim * ( 1.0f - shade * base::clamp ( far * 0.5f, 0.0f, 1.0f ) );

			draw::canvas_sample ( source, cx + dx * scale * cx, cy + dy * scale * cy, pixel );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] *= light;
		}
	}
}

void fx::light_leak ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float reach = base::most ( values [ 2 ] [ 0 ] / 100.0f, 0.01f ) * static_cast < float > ( picture.width );
	float drift = static_cast < float > ( when.time ) * values [ 3 ] [ 0 ];
	float cx = static_cast < float > ( picture.width ) * ( 0.5f + 0.5f * base::sine ( drift * 2.0f * base::pi ) );
	float cy = static_cast < float > ( picture.height ) * 0.2f;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = ( static_cast < float > ( y ) + 0.5f - cy ) * 0.6f;
			float glow = base::clamp ( 1.0f - base::root ( dx * dx + dy * dy ) / reach, 0.0f, 1.0f );

			glow = glow * glow * amount;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::least ( pixel [ c ] + linear ( values [ 0 ] [ c ] ) * glow * pixel [ 3 ], pixel [ 3 ] );
		}
	}
}

void fx::spotlight ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float cx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float radius = values [ 1 ] [ 0 ];
	float soft = base::most ( values [ 2 ] [ 0 ], 1.0f );
	float dark = base::clamp ( values [ 3 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float outside = base::clamp ( ( base::root ( dx * dx + dy * dy ) - radius ) / soft, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] *= 1.0f - dark * outside;
		}
	}
}

void fx::edge_fade ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas soft;

	if ( values [ 0 ] [ 0 ] < 0.5f )
		return;

	copy_canvas ( picture, soft );
	blur_canvas ( soft, values [ 0 ] [ 0 ], values [ 0 ] [ 0 ] );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float keep = pixel [ 3 ] > 0.0f ? base::clamp ( ( soft.rgba [ i * 4 + 3 ] / pixel [ 3 ] - 0.5f ) * 2.0f, 0.0f, 1.0f ) : 0.0f;

		for ( int32_t c = 0; c < 4; c++ )
			pixel [ c ] *= keep;
	}
}

void fx::shear ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float across = values [ 0 ] [ 0 ] / 100.0f;
	float down = values [ 1 ] [ 0 ] / 100.0f;
	float cx = static_cast < float > ( picture.width ) * 0.5f;
	float cy = static_cast < float > ( picture.height ) * 0.5f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;

			draw::canvas_sample ( source, px - ( py - cy ) * across, py - ( px - cx ) * down, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::mirror_four ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float cx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;

			draw::canvas_sample ( source, cx - base::absolute ( px - cx ), cy - base::absolute ( py - cy ), picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::block_displace ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	int32_t cell = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 2, 4096 );
	float amount = values [ 1 ] [ 0 ];
	uint32_t seed = static_cast < uint32_t > ( static_cast < int32_t > ( values [ 2 ] [ 0 ] ) ) + static_cast < uint32_t > ( static_cast < int32_t > ( base::floor ( static_cast < float > ( when.time ) * values [ 3 ] [ 0 ] ) ) ) * 131u;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			uint32_t bx = static_cast < uint32_t > ( x / cell );
			uint32_t by = static_cast < uint32_t > ( y / cell );
			float dx = base::round ( ( noise_at ( bx, by, seed ) - 0.5f ) * 2.0f * amount );
			float dy = base::round ( ( noise_at ( bx, by, seed + 9u ) - 0.5f ) * 2.0f * amount );

			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f + dx, static_cast < float > ( y ) + 0.5f + dy, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::scatter ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float amount = values [ 0 ] [ 0 ];
	uint32_t seed = values [ 1 ] [ 0 ] >= 0.5f ? when.seed : 7u;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			int32_t from_x = base::clamp ( x + static_cast < int32_t > ( base::round ( ( noise_at ( static_cast < uint32_t > ( x ), static_cast < uint32_t > ( y ), seed ) - 0.5f ) * 2.0f * amount ) ), 0, picture.width - 1 );
			int32_t from_y = base::clamp ( y + static_cast < int32_t > ( base::round ( ( noise_at ( static_cast < uint32_t > ( x ), static_cast < uint32_t > ( y ), seed + 5u ) - 0.5f ) * 2.0f * amount ) ), 0, picture.height - 1 );

			for ( int32_t c = 0; c < 4; c++ )
				picture.rgba [ ( y * picture.width + x ) * 4 + c ] = source.rgba [ ( from_y * picture.width + from_x ) * 4 + c ];
		}
	}
}

void fx::engrave ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float pitch = base::most ( values [ 2 ] [ 0 ], 2.0f );
	float angle = values [ 3 ] [ 0 ] * base::pi / 180.0f;
	float ax = -base::sine ( angle );
	float ay = base::cosine ( angle );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float rgb [ 3 ];

			if ( !color_get ( pixel, rgb ) )
				continue;

			float across = ( ( static_cast < float > ( x ) + 0.5f ) * ax + ( static_cast < float > ( y ) + 0.5f ) * ay ) / pitch;
			float inside = base::absolute ( across - base::floor ( across ) - 0.5f ) * 2.0f;
			float ink = base::clamp ( ( ( 1.0f - luma_of ( rgb ) ) - inside ) * pitch * 0.5f + 0.5f, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				rgb [ c ] = base::mix ( values [ 1 ] [ c ], values [ 0 ] [ c ], ink );

			color_put ( pixel, rgb );
		}
	}
}

void fx::color_vignette ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float open = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float cx = static_cast < float > ( picture.width ) * 0.5f;
	float cy = static_cast < float > ( picture.height ) * 0.5f;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float dx = ( static_cast < float > ( x ) + 0.5f - cx ) / cx;
			float dy = ( static_cast < float > ( y ) + 0.5f - cy ) / cy;
			float edge = base::clamp ( ( base::root ( dx * dx + dy * dy ) - open ) / base::most ( 1.4142f - open, 0.01f ), 0.0f, 1.0f );

			edge = edge * edge * amount;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::mix ( pixel [ c ], linear ( values [ 0 ] [ c ] ) * pixel [ 3 ], edge );
		}
	}
}

void fx::crop ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float left = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float right = static_cast < float > ( picture.width ) * ( 1.0f - values [ 1 ] [ 0 ] / 100.0f );
	float top = static_cast < float > ( picture.height ) * values [ 2 ] [ 0 ] / 100.0f;
	float bottom = static_cast < float > ( picture.height ) * ( 1.0f - values [ 3 ] [ 0 ] / 100.0f );
	float soft = base::most ( values [ 4 ] [ 0 ], 0.5f );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float inside = base::least ( base::least ( px - left, right - px ), base::least ( py - top, bottom - py ) );
			float keep = base::clamp ( inside / soft + 0.5f, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] *= keep;
		}
	}
}

void fx::color_bars ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	const float bars [ 7 ] [ 3 ] = { { 0.75f, 0.75f, 0.75f }, { 0.75f, 0.75f, 0.0f }, { 0.0f, 0.75f, 0.75f }, { 0.0f, 0.75f, 0.0f }, { 0.75f, 0.0f, 0.75f }, { 0.75f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.75f } };
	float level = base::clamp ( values [ 0 ] [ 0 ] / 75.0f, 0.0f, 1.3333f );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			int32_t bar = base::clamp ( x * 7 / base::most ( picture.width, 1 ), 0, 6 );
			bool ramp = y * 4 >= picture.height * 3;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = linear ( ramp ? static_cast < float > ( x ) / static_cast < float > ( base::most ( picture.width - 1, 1 ) ) : base::clamp ( bars [ bar ] [ c ] * level, 0.0f, 1.0f ) ) * pixel [ 3 ];
		}
	}
}

void fx::plasma ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float size = base::most ( values [ 0 ] [ 0 ], 4.0f );
	float drift = static_cast < float > ( when.time ) * values [ 1 ] [ 0 ] + values [ 2 ] [ 0 ] / 360.0f;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float px = ( static_cast < float > ( x ) + 0.5f ) / size;
			float py = ( static_cast < float > ( y ) + 0.5f ) / size;
			float wave = base::sine ( px + drift * 6.2832f ) + base::sine ( py * 1.3f - drift * 4.0f ) + base::sine ( ( px + py ) * 0.7f + drift * 2.0f ) + base::sine ( base::root ( px * px + py * py ) - drift * 5.0f );
			float hsl [ 3 ] = { ( wave + 4.0f ) * 45.0f + values [ 3 ] [ 0 ], 0.75f, 0.5f };
			float rgb [ 3 ];

			from_hsl ( hsl, rgb );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = linear ( rgb [ c ] ) * pixel [ 3 ];
		}
	}
}

void fx::sunburst ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float cx = static_cast < float > ( picture.width ) * values [ 2 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 2 ] [ 1 ] / 100.0f;
	float count = base::clamp ( base::round ( values [ 3 ] [ 0 ] ), 2.0f, 200.0f );
	float turn = ( values [ 4 ] [ 0 ] + static_cast < float > ( when.time ) * values [ 5 ] [ 0 ] ) * base::pi / 180.0f;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float far = base::root ( dx * dx + dy * dy );
			float slice = ( base::angle_of ( dy, dx ) - turn ) / ( 2.0f * base::pi ) * count;
			float inside = base::absolute ( slice - base::floor ( slice ) - 0.5f ) * 2.0f;
			float edge = base::clamp ( ( inside - 0.5f ) * far * 2.0f * base::pi / count * 0.5f + 0.5f, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::mix ( linear ( values [ 0 ] [ c ] ), linear ( values [ 1 ] [ c ] ), edge ) * pixel [ 3 ];
		}
	}
}

void fx::rings ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float cx = static_cast < float > ( picture.width ) * values [ 2 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 2 ] [ 1 ] / 100.0f;
	float wide = base::most ( values [ 3 ] [ 0 ], 2.0f );
	float flow = static_cast < float > ( when.time ) * values [ 4 ] [ 0 ];

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float band = base::root ( dx * dx + dy * dy ) / wide - flow;
			float inside = base::absolute ( band - 2.0f * base::floor ( band * 0.5f ) - 1.0f );
			float edge = base::clamp ( ( inside - 0.5f ) * wide + 0.5f, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::mix ( linear ( values [ 0 ] [ c ] ), linear ( values [ 1 ] [ c ] ), edge ) * pixel [ 3 ];
		}
	}
}

void fx::starfield ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t cell = base::clamp ( static_cast < int32_t > ( values [ 2 ] [ 0 ] + 0.5f ), 4, 2048 );
	float twinkle = values [ 3 ] [ 0 ];
	uint32_t seed = static_cast < uint32_t > ( static_cast < int32_t > ( values [ 4 ] [ 0 ] ) );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float light = 0.0f;

			for ( int32_t v = -1; v <= 1; v++ )
				for ( int32_t h = -1; h <= 1; h++ ) {
					uint32_t bx = static_cast < uint32_t > ( x / cell + h );
					uint32_t by = static_cast < uint32_t > ( y / cell + v );
					float sx = ( static_cast < float > ( x / cell + h ) + noise_at ( bx, by, seed ) ) * static_cast < float > ( cell );
					float sy = ( static_cast < float > ( y / cell + v ) + noise_at ( bx, by, seed + 3u ) ) * static_cast < float > ( cell );
					float size = 0.6f + 1.6f * noise_at ( bx, by, seed + 11u );
					float pulse = 0.6f + 0.4f * base::sine ( ( static_cast < float > ( when.time ) * twinkle + noise_at ( bx, by, seed + 17u ) ) * 2.0f * base::pi );
					float dx = static_cast < float > ( x ) + 0.5f - sx;
					float dy = static_cast < float > ( y ) + 0.5f - sy;

					light = base::most ( light, base::clamp ( size - base::root ( dx * dx + dy * dy ), 0.0f, 1.0f ) * pulse );
				}

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::mix ( linear ( values [ 1 ] [ c ] ), linear ( values [ 0 ] [ c ] ), light ) * pixel [ 3 ];
		}
	}
}

void fx::spiral ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float cx = static_cast < float > ( picture.width ) * values [ 2 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( picture.height ) * values [ 2 ] [ 1 ] / 100.0f;
	float arms = base::clamp ( base::round ( values [ 3 ] [ 0 ] ), 1.0f, 64.0f );
	float tight = base::most ( values [ 4 ] [ 0 ], 2.0f );
	float turn = static_cast < float > ( when.time ) * values [ 5 ] [ 0 ];

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float far = base::root ( dx * dx + dy * dy );
			float band = base::angle_of ( dy, dx ) / ( 2.0f * base::pi ) * arms + far / tight - turn;
			float inside = base::absolute ( band - base::floor ( band ) - 0.5f ) * 2.0f;
			float edge = base::clamp ( ( inside - 0.5f ) * base::least ( tight, far * 2.0f * base::pi / arms ) * 0.5f + 0.5f, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::mix ( linear ( values [ 0 ] [ c ] ), linear ( values [ 1 ] [ c ] ), edge ) * pixel [ 3 ];
		}
	}
}

void fx::gradient_three ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float angle = values [ 3 ] [ 0 ] * base::pi / 180.0f;
	float ax = base::cosine ( angle );
	float ay = base::sine ( angle );
	float half_w = static_cast < float > ( picture.width ) * 0.5f;
	float half_h = static_cast < float > ( picture.height ) * 0.5f;
	float span = base::most ( base::absolute ( ax ) * half_w + base::absolute ( ay ) * half_h, 0.001f );
	float middle = base::clamp ( values [ 4 ] [ 0 ] / 100.0f, 0.01f, 0.99f );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float t = base::clamp ( ( ( static_cast < float > ( x ) + 0.5f - half_w ) * ax + ( static_cast < float > ( y ) + 0.5f - half_h ) * ay ) / span * 0.5f + 0.5f, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ ) {
				float made = t < middle ? base::mix ( linear ( values [ 0 ] [ c ] ), linear ( values [ 1 ] [ c ] ), t / middle ) : base::mix ( linear ( values [ 1 ] [ c ] ), linear ( values [ 2 ] [ c ] ), ( t - middle ) / ( 1.0f - middle ) );

				pixel [ c ] = made * pixel [ 3 ];
			}
		}
	}
}

void fx::scenes_add ( ) {
	with_number ( with_number ( with_number ( catalog_add ( "vhs", "VHS", "Stylize", "Old videotape: color that bleeds sideways, lines that wobble and rolling static.", vhs ), "bleed", 4.0f, 0.0f, 100.0f, "How far red and blue smear apart, in pixels" ), "wobble", 3.0f, 0.0f, 200.0f, "How far lines slip sideways, in pixels" ), "static", 40.0f, 0.0f, 100.0f, "Strength of the line noise in percent" );
	with_number ( with_number ( with_number ( catalog_add ( "crt", "CRT screen", "Stylize", "An old glass monitor: curved picture, dark scanlines and shaded corners.", crt ), "curve", 40.0f, 0.0f, 100.0f, "How much the glass bulges" ), "lines", 60.0f, 0.0f, 100.0f, "Scanline strength in percent" ), "corners", 50.0f, 0.0f, 100.0f, "Corner shading in percent" );
	with_number ( with_number ( with_number ( with_color ( catalog_add ( "light_leak", "Light leak", "Stylize", "A warm wash of light that drifts across the top of the picture, like a leaky film camera.", light_leak ), "color", 0xFF8A3C, "Color of the light" ), "amount", 60.0f, 0.0f, 100.0f, "Strength in percent" ), "size", 60.0f, 1.0f, 300.0f, "Reach in percent of the width" ), "speed", 0.1f, 0.0f, 5.0f, "Sweeps per second" );
	with_number ( with_number ( with_number ( with_point ( catalog_add ( "spotlight", "Spotlight", "Stylize", "Darkens everything outside a soft circle of light.", spotlight ), "center", 50.0f, 50.0f, "Center, in percent of width and height" ), "radius", 200.0f, 0.0f, 20000.0f, "Radius of the lit circle in pixels" ), "softness", 120.0f, 1.0f, 20000.0f, "Width of the soft edge in pixels" ), "darkness", 80.0f, 0.0f, 100.0f, "How dark the outside gets, in percent" );
	with_number ( catalog_add ( "edge_fade", "Feather edges", "Stylize", "Fades the layer out toward its own edges.", edge_fade ), "amount", 12.0f, 0.0f, 500.0f, "Width of the fade in pixels" );
	with_number ( with_number ( catalog_add ( "shear", "Shear", "Distort", "Slants the picture sideways, upward or both.", shear ), "across", 20.0f, -400.0f, 400.0f, "Sideways slant in percent" ), "down", 0.0f, -400.0f, 400.0f, "Vertical slant in percent" );
	with_point ( catalog_add ( "mirror_four", "Four-way mirror", "Distort", "Mirrors the top-left corner into all four quarters around a point.", mirror_four ), "center", 50.0f, 50.0f, "Where the four copies meet, in percent" );
	with_number ( with_number ( with_number ( with_number ( catalog_add ( "block_displace", "Block displace", "Distort", "Cuts the picture into squares and knocks each one out of place.", block_displace ), "size", 32.0f, 2.0f, 4096.0f, "Square size in pixels" ), "amount", 12.0f, 0.0f, 2000.0f, "Largest shift in pixels" ), "seed", 1.0f, 0.0f, 100000.0f, "Picks a different random pattern" ), "speed", 0.0f, 0.0f, 120.0f, "New patterns per second" );
	with_number ( with_number ( catalog_add ( "scatter", "Scatter", "Stylize", "Shuffles nearby pixels for a frosted, grainy look.", scatter ), "amount", 6.0f, 0.0f, 500.0f, "How far pixels may move" ), "moving", 0.0f, 0.0f, 1.0f, "1 reshuffles every frame" );
	with_number ( with_number ( with_color ( with_color ( catalog_add ( "engrave", "Engrave", "Stylize", "Redraws the picture as ruled lines that swell in the dark areas, like a banknote.", engrave ), "ink", 0x14181D, "Line color" ), "paper", 0xF2EDE0, "Background color" ), "spacing", 6.0f, 2.0f, 200.0f, "Distance between lines in pixels" ), "angle", 45.0f, -3600.0f, 3600.0f, "Line direction in degrees" );
	with_number ( with_number ( with_color ( catalog_add ( "color_vignette", "Color vignette", "Stylize", "Fades the corners toward any color, not only black.", color_vignette ), "color", 0x14181D, "Color at the corners" ), "amount", 70.0f, 0.0f, 100.0f, "Strength in percent" ), "size", 40.0f, 0.0f, 100.0f, "How much of the middle stays clear, in percent" );

	kind& trim = catalog_add ( "crop", "Crop", "Distort", "Cuts the edges of the layer away, with an optional soft edge.", crop );

	with_number ( trim, "left", 10.0f, 0.0f, 100.0f, "Cut from the left, in percent of the width" );
	with_number ( trim, "right", 10.0f, 0.0f, 100.0f, "Cut from the right" );
	with_number ( trim, "top", 10.0f, 0.0f, 100.0f, "Cut from the top, in percent of the height" );
	with_number ( trim, "bottom", 10.0f, 0.0f, 100.0f, "Cut from the bottom" );
	with_number ( trim, "feather", 0.0f, 0.0f, 2000.0f, "Soft edge in pixels" );
	with_number ( catalog_add ( "color_bars", "Color bars", "Generate", "Fills the layer with television test bars and a gray ramp along the bottom.", color_bars ), "level", 75.0f, 0.0f, 100.0f, "Bar brightness in percent; 75 is the broadcast standard" );
	with_number ( with_number ( with_number ( with_number ( catalog_add ( "plasma", "Plasma", "Generate", "Fills the layer with flowing bands of color that move on their own.", plasma ), "size", 60.0f, 4.0f, 4000.0f, "Size of the waves in pixels" ), "speed", 0.2f, 0.0f, 10.0f, "How fast it flows" ), "evolution", 0.0f, -36000.0f, 36000.0f, "Shape of the pattern, in degrees" ), "hue", 0.0f, -3600.0f, 3600.0f, "Shifts every color around the wheel" );

	kind& burst = catalog_add ( "sunburst", "Sunburst", "Generate", "Fills the layer with rays fanning out from a point, which can turn over time.", sunburst );

	with_color ( burst, "first", 0xE6C34A, "First ray color" );
	with_color ( burst, "second", 0xD9A93A, "Second ray color" );
	with_point ( burst, "center", 50.0f, 50.0f, "Where the rays meet, in percent" );
	with_number ( burst, "rays", 16.0f, 2.0f, 200.0f, "Number of rays of each color" );
	with_number ( burst, "angle", 0.0f, -36000.0f, 36000.0f, "Rotation in degrees" );
	with_number ( burst, "speed", 0.0f, -3600.0f, 3600.0f, "Degrees per second" );
	with_number ( with_number ( with_point ( with_color ( with_color ( catalog_add ( "rings", "Rings", "Generate", "Fills the layer with two-color rings around a point that can flow outward.", rings ), "first", 0xE6C34A, "First ring color" ), "second", 0x14181D, "Second ring color" ), "center", 50.0f, 50.0f, "Center, in percent" ), "width", 40.0f, 2.0f, 4000.0f, "Ring width in pixels" ), "speed", 0.0f, -50.0f, 50.0f, "Rings per second flowing outward" );
	with_number ( with_number ( with_number ( with_color ( with_color ( catalog_add ( "starfield", "Starfield", "Generate", "Fills the layer with small twinkling stars on a flat sky.", starfield ), "stars", 0xFFFFFF, "Star color" ), "sky", 0x0B0D12, "Sky color" ), "spacing", 40.0f, 4.0f, 2048.0f, "Average distance between stars in pixels" ), "twinkle", 0.5f, 0.0f, 20.0f, "Twinkles per second" ), "seed", 1.0f, 0.0f, 100000.0f, "Picks a different sky" );

	kind& swirl = catalog_add ( "spiral", "Spiral", "Generate", "Fills the layer with spiral arms around a point that can spin.", spiral );

	with_color ( swirl, "first", 0xE6C34A, "First arm color" );
	with_color ( swirl, "second", 0x14181D, "Second arm color" );
	with_point ( swirl, "center", 50.0f, 50.0f, "Center, in percent" );
	with_number ( swirl, "arms", 3.0f, 1.0f, 64.0f, "Number of arms" );
	with_number ( swirl, "tightness", 80.0f, 2.0f, 4000.0f, "Distance between turns in pixels" );
	with_number ( swirl, "speed", 0.0f, -20.0f, 20.0f, "Turns per second" );
	with_number ( with_number ( with_color ( with_color ( with_color ( catalog_add ( "gradient_three", "Three-color gradient", "Generate", "Fills the layer's shape with a straight blend through three colors.", gradient_three ), "start", 0x14181D, "Color at the start" ), "middle", 0xE5484D, "Color in the middle" ), "end", 0xE6C34A, "Color at the end" ), "angle", 90.0f, -3600.0f, 3600.0f, "Direction in degrees" ), "midpoint", 50.0f, 1.0f, 99.0f, "Where the middle color sits, in percent" );
}