#include "fx/extras/extras.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::extra_over ( float* pixel, const float tint [ 4 ], float cover ) {
	cover = base::clamp ( cover, 0.0f, 1.0f );

	for ( int32_t c = 0; c < 4; c++ )
		pixel [ c ] = tint [ c ] * cover + pixel [ c ] * ( 1.0f - cover );
}

float fx::extra_light ( const float* pixel ) {
	return pixel [ 3 ] > 0.0001f ? ( pixel [ 0 ] * 0.2126f + pixel [ 1 ] * 0.7152f + pixel [ 2 ] * 0.0722f ) / pixel [ 3 ] : 0.0f;
}

void fx::camera_shake ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float beat = static_cast < float > ( when.time ) * base::most ( values [ 1 ] [ 0 ], 0.01f );
	uint32_t seed = when.seed + static_cast < uint32_t > ( values [ 2 ] [ 0 ] );
	float move_x = ( noise_smooth ( beat, 0.5f, 0.0f, seed ) - 0.5f ) * 2.0f * values [ 0 ] [ 0 ];
	float move_y = ( noise_smooth ( beat, 7.5f, 0.0f, seed + 31u ) - 0.5f ) * 2.0f * values [ 0 ] [ 0 ];

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ )
		for ( int32_t x = 0; x < picture.width; x++ )
			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f - move_x, static_cast < float > ( y ) + 0.5f - move_y, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
}

void fx::jitter_rows ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float band = base::most ( values [ 1 ] [ 0 ], 1.0f );
	uint32_t seed = when.seed + static_cast < uint32_t > ( when.time * static_cast < double > ( values [ 2 ] [ 0 ] ) ) * 131u;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		float push = ( noise_at ( static_cast < uint32_t > ( static_cast < float > ( y ) / band ), 3u, seed ) - 0.5f ) * 2.0f * values [ 0 ] [ 0 ];

		for ( int32_t x = 0; x < picture.width; x++ )
			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f - push, static_cast < float > ( y ) + 0.5f, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
	}
}

void fx::pixel_stretch ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float line = values [ 0 ] [ 0 ] / 100.0f * static_cast < float > ( picture.width );
	bool right = values [ 1 ] [ 0 ] >= 0.5f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;

			if ( right ? px > line : px < line )
				draw::canvas_sample ( source, base::clamp ( line, 0.5f, static_cast < float > ( picture.width ) - 0.5f ), static_cast < float > ( y ) + 0.5f, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::mirror_tile ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float wide = static_cast < float > ( picture.width );
	float tall = static_cast < float > ( picture.height );
	float scale = base::most ( values [ 0 ] [ 0 ] / 100.0f, 0.02f );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float u = ( ( static_cast < float > ( x ) + 0.5f - wide * 0.5f ) / scale + wide * 0.5f + values [ 1 ] [ 0 ] / 100.0f * wide ) / wide;
			float v = ( ( static_cast < float > ( y ) + 0.5f - tall * 0.5f ) / scale + tall * 0.5f + values [ 1 ] [ 1 ] / 100.0f * tall ) / tall;

			u = u * 0.5f - base::floor ( u * 0.5f );
			v = v * 0.5f - base::floor ( v * 0.5f );
			u = u < 0.5f ? u * 2.0f : 2.0f - u * 2.0f;
			v = v < 0.5f ? v * 2.0f : 2.0f - v * 2.0f;
			draw::canvas_sample ( source, base::clamp ( u * wide, 0.5f, wide - 0.5f ), base::clamp ( v * tall, 0.5f, tall - 0.5f ), picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::squeeze ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float wide = static_cast < float > ( picture.width );
	float tall = static_cast < float > ( picture.height );
	float across = base::most ( values [ 0 ] [ 0 ] / 100.0f, 0.01f );
	float down = base::most ( values [ 1 ] [ 0 ] / 100.0f, 0.01f );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float sx = wide * 0.5f + ( static_cast < float > ( x ) + 0.5f - wide * 0.5f ) / across;
			float sy = tall * 0.5f + ( static_cast < float > ( y ) + 0.5f - tall * 0.5f ) / down;
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			out [ 0 ] = out [ 1 ] = out [ 2 ] = out [ 3 ] = 0.0f;

			if ( sx >= 0.0f && sy >= 0.0f && sx <= wide && sy <= tall )
				draw::canvas_sample ( source, sx, sy, out );
		}
	}
}

void fx::hue_range_shift ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float from [ 3 ];
	float reach = base::most ( values [ 1 ] [ 0 ], 2.0f );
	float turn = values [ 2 ] [ 0 ];

	to_hsl ( values [ 0 ], from );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float hsl [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		to_hsl ( rgb, hsl );

		float apart = base::absolute ( hsl [ 0 ] - from [ 0 ] );

		apart = base::least ( apart, 360.0f - apart );

		float share = base::clamp ( ( reach - apart ) / ( reach * 0.5f ), 0.0f, 1.0f ) * base::clamp ( hsl [ 1 ] * 4.0f, 0.0f, 1.0f );

		hsl [ 0 ] += turn * share;
		from_hsl ( hsl, rgb );
		color_put ( pixel, rgb );
	}
}

void fx::channel_swap ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	const int32_t orders [ 6 ] [ 3 ] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } };
	const int32_t* order = orders [ base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 0, 5 ) ];

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float kept [ 3 ] = { pixel [ 0 ], pixel [ 1 ], pixel [ 2 ] };

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = kept [ order [ c ] ];
	}
}

void fx::shadow_tint ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 1 ] [ 0 ] / 100.0f;
	float range = base::most ( values [ 2 ] [ 0 ] / 100.0f, 0.01f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float share = base::clamp ( 1.0f - luma_of ( rgb ) / range, 0.0f, 1.0f ) * amount;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( rgb [ c ] + ( values [ 0 ] [ c ] - rgb [ c ] ) * share * 0.6f, 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::hatch ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gap = base::most ( values [ 0 ] [ 0 ], 2.0f );
	float paper [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	float ink [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	color_put ( paper, values [ 1 ] );
	color_put ( ink, values [ 2 ] );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float cover = pixel [ 3 ];
			float gloom = 1.0f - base::clamp ( base::root ( base::most ( extra_light ( pixel ), 0.0f ) ), 0.0f, 1.0f );
			float dark = gloom * gloom * 1.6f;
			float one = static_cast < float > ( x + y ) / gap;
			float two = static_cast < float > ( x - y ) / gap;
			float first = base::absolute ( one - base::floor ( one ) - 0.5f ) * 2.0f;
			float second = base::absolute ( two - base::floor ( two ) - 0.5f ) * 2.0f;
			float line = base::clamp ( ( dark * 1.2f - first ) * gap * 0.5f, 0.0f, 1.0f );

			line = base::most ( line, base::clamp ( ( ( dark - 0.5f ) * 1.6f - second ) * gap * 0.5f, 0.0f, 1.0f ) );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = ( paper [ c ] * ( 1.0f - line ) + ink [ c ] * line ) * cover;
		}
	}
}

void fx::line_screen ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gap = base::most ( values [ 0 ] [ 0 ], 2.0f );
	float paper [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	float ink [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	color_put ( paper, values [ 1 ] );
	color_put ( ink, values [ 2 ] );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		float spot = ( static_cast < float > ( y ) + 0.5f ) / gap;
		float away = base::absolute ( spot - base::floor ( spot ) - 0.5f ) * 2.0f;

		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float cover = pixel [ 3 ];
			float gloom = 1.0f - base::clamp ( base::root ( base::most ( extra_light ( pixel ), 0.0f ) ), 0.0f, 1.0f );
			float dark = gloom * gloom * 1.6f;
			float line = base::clamp ( ( dark - away ) * gap * 0.5f + 0.5f, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = ( paper [ c ] * ( 1.0f - line ) + ink [ c ] * line ) * cover;
		}
	}
}

void fx::neon_edges ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	draw::canvas lines;
	float strength = values [ 1 ] [ 0 ] / 100.0f * 5.0f;
	float tint [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	color_put ( tint, values [ 0 ] );
	copy_canvas ( picture, source );
	copy_canvas ( picture, lines );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float around [ 9 ];
			float* out = lines.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t i = 0; i < 9; i++ ) {
				const float* seen = source.rgba.data ( ) + ( base::clamp ( y + i / 3 - 1, 0, picture.height - 1 ) * picture.width + base::clamp ( x + i % 3 - 1, 0, picture.width - 1 ) ) * 4;

				around [ i ] = seen [ 0 ] * 0.2126f + seen [ 1 ] * 0.7152f + seen [ 2 ] * 0.0722f + seen [ 3 ] * 0.5f;
			}

			float across = around [ 2 ] + 2.0f * around [ 5 ] + around [ 8 ] - around [ 0 ] - 2.0f * around [ 3 ] - around [ 6 ];
			float down = around [ 6 ] + 2.0f * around [ 7 ] + around [ 8 ] - around [ 0 ] - 2.0f * around [ 1 ] - around [ 2 ];
			float edge = base::clamp ( base::root ( across * across + down * down ) * strength, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 4; c++ )
				out [ c ] = tint [ c ] * edge;
		}
	}

	copy_canvas ( lines, source );

	if ( values [ 2 ] [ 0 ] > 0.25f )
		blur_canvas ( source, values [ 2 ] [ 0 ], values [ 2 ] [ 0 ] );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;

		for ( int32_t c = 0; c < 4; c++ )
			pixel [ c ] = base::clamp ( lines.rgba [ i * 4 + c ] + source.rgba [ i * 4 + c ] * 0.8f, 0.0f, 1.0f );

		pixel [ 3 ] = base::most ( pixel [ 3 ], base::most ( pixel [ 0 ], base::most ( pixel [ 1 ], pixel [ 2 ] ) ) );
	}
}

void fx::tiles_shuffle ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float size = base::most ( values [ 0 ] [ 0 ], 4.0f );
	float reach = values [ 1 ] [ 0 ];
	uint32_t seed = when.seed + static_cast < uint32_t > ( values [ 2 ] [ 0 ] );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			uint32_t column = static_cast < uint32_t > ( static_cast < float > ( x ) / size );
			uint32_t row = static_cast < uint32_t > ( static_cast < float > ( y ) / size );
			float sx = static_cast < float > ( x ) + 0.5f + ( noise_at ( column, row, seed ) - 0.5f ) * 2.0f * reach;
			float sy = static_cast < float > ( y ) + 0.5f + ( noise_at ( column, row, seed + 53u ) - 0.5f ) * 2.0f * reach;

			draw::canvas_sample ( source, base::clamp ( sx, 0.5f, static_cast < float > ( picture.width ) - 0.5f ), base::clamp ( sy, 0.5f, static_cast < float > ( picture.height ) - 0.5f ), picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::rain ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float length = base::most ( values [ 1 ] [ 0 ], 2.0f );
	float lean = values [ 2 ] [ 0 ] / 100.0f;
	float fall = static_cast < float > ( when.time ) * values [ 3 ] [ 0 ];
	const float tint [ 4 ] = { 0.75f, 0.8f, 0.9f, 1.0f };

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float slanted = static_cast < float > ( x ) + static_cast < float > ( y ) * lean;
			uint32_t column = static_cast < uint32_t > ( static_cast < int32_t > ( base::floor ( slanted / 3.0f ) ) + 100000 );
			float drop = noise_at ( column, 1u, when.seed );
			float speed = 0.7f + noise_at ( column, 2u, when.seed ) * 0.6f;
			float spot = ( static_cast < float > ( y ) - fall * speed ) / ( length * 6.0f ) + drop * 17.0f;
			float along = spot - base::floor ( spot );

			if ( drop < amount * 0.35f && along < 1.0f / 6.0f )
				extra_over ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, tint, along * 6.0f * 0.45f );
		}
	}
}

void fx::snow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float size = base::most ( values [ 1 ] [ 0 ], 1.0f );
	float fall = static_cast < float > ( when.time ) * values [ 2 ] [ 0 ];
	float cell = size * 8.0f;
	const float tint [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	for ( int32_t layer = 0; layer < 3; layer++ ) {
		float depth = 1.0f - static_cast < float > ( layer ) * 0.28f;

		for ( int32_t y = 0; y < picture.height; y++ ) {
			for ( int32_t x = 0; x < picture.width; x++ ) {
				float drift = base::sine ( static_cast < float > ( when.time ) * 0.8f + static_cast < float > ( layer ) * 2.0f ) * cell * 0.3f;
				float px = ( static_cast < float > ( x ) + drift ) / ( cell * depth );
				float py = ( static_cast < float > ( y ) - fall * depth ) / ( cell * depth );
				uint32_t column = static_cast < uint32_t > ( static_cast < int32_t > ( base::floor ( px ) ) + 100000 );
				uint32_t row = static_cast < uint32_t > ( static_cast < int32_t > ( base::floor ( py ) ) + 100000 );
				uint32_t seed = when.seed + static_cast < uint32_t > ( layer ) * 71u;

				if ( noise_at ( column, row, seed ) > amount * 0.6f )
					continue;

				float dx = px - base::floor ( px ) - ( 0.2f + noise_at ( column, row, seed + 1u ) * 0.6f );
				float dy = py - base::floor ( py ) - ( 0.2f + noise_at ( column, row, seed + 2u ) * 0.6f );
				float away = base::root ( dx * dx + dy * dy ) * cell * depth;

				extra_over ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, tint, ( size * depth * 0.5f - away + 0.5f ) * ( 0.5f + 0.5f * depth ) );
			}
		}
	}
}

void fx::bokeh ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t count = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 0, 400 );
	float size = base::most ( values [ 1 ] [ 0 ], 2.0f );
	float glow = values [ 2 ] [ 0 ] / 100.0f;
	float tint [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	uint32_t seed = when.seed + static_cast < uint32_t > ( values [ 4 ] [ 0 ] );

	color_put ( tint, values [ 3 ] );

	for ( int32_t i = 0; i < count; i++ ) {
		uint32_t each = static_cast < uint32_t > ( i );
		float cx = noise_at ( each, 1u, seed ) * static_cast < float > ( picture.width );
		float cy = noise_at ( each, 2u, seed ) * static_cast < float > ( picture.height ) + base::sine ( static_cast < float > ( when.time ) * 0.4f + static_cast < float > ( i ) ) * size * 0.3f;
		float radius = size * ( 0.4f + noise_at ( each, 3u, seed ) * 0.9f );
		float bright = glow * ( 0.25f + noise_at ( each, 4u, seed ) * 0.5f );
		int32_t x0 = base::most ( static_cast < int32_t > ( cx - radius - 2.0f ), 0 );
		int32_t x1 = base::least ( static_cast < int32_t > ( cx + radius + 2.0f ), picture.width - 1 );
		int32_t y0 = base::most ( static_cast < int32_t > ( cy - radius - 2.0f ), 0 );
		int32_t y1 = base::least ( static_cast < int32_t > ( cy + radius + 2.0f ), picture.height - 1 );

		for ( int32_t y = y0; y <= y1; y++ ) {
			for ( int32_t x = x0; x <= x1; x++ ) {
				float dx = static_cast < float > ( x ) + 0.5f - cx;
				float dy = static_cast < float > ( y ) + 0.5f - cy;
				float away = base::root ( dx * dx + dy * dy );
				float disc = base::clamp ( radius - away + 0.5f, 0.0f, 1.0f ) * ( 0.7f + 0.3f * base::clamp ( away / radius, 0.0f, 1.0f ) );
				float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

				for ( int32_t c = 0; c < 3; c++ )
					pixel [ c ] = base::clamp ( pixel [ c ] + tint [ c ] * disc * bright, 0.0f, 1.0f );

				pixel [ 3 ] = base::clamp ( base::most ( pixel [ 3 ], base::most ( pixel [ 0 ], base::most ( pixel [ 1 ], pixel [ 2 ] ) ) ), 0.0f, 1.0f );
			}
		}
	}
}

void fx::speed_lines ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float wide = static_cast < float > ( picture.width );
	float tall = static_cast < float > ( picture.height );
	float cx = values [ 0 ] [ 0 ] / 100.0f * wide;
	float cy = values [ 0 ] [ 1 ] / 100.0f * tall;
	float count = base::most ( values [ 1 ] [ 0 ], 4.0f );
	float clear = values [ 2 ] [ 0 ] / 100.0f * base::least ( wide, tall ) * 0.5f;
	float tint [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	uint32_t seed = when.seed + static_cast < uint32_t > ( when.time * static_cast < double > ( values [ 4 ] [ 0 ] ) ) * 17u;

	color_put ( tint, values [ 3 ] );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = static_cast < float > ( x ) + 0.5f - cx;
			float dy = static_cast < float > ( y ) + 0.5f - cy;
			float away = base::root ( dx * dx + dy * dy );
			float around = ( base::angle_of ( dy, dx ) / ( base::pi * 2.0f ) + 0.5f ) * count;
			uint32_t wedge = static_cast < uint32_t > ( around );
			float inside = around - base::floor ( around );
			float thick = 0.1f + noise_at ( wedge, 1u, seed ) * 0.35f;
			float start = clear * ( 0.8f + noise_at ( wedge, 2u, seed ) * 1.2f );
			float edge = ( thick - base::absolute ( inside - 0.5f ) ) * away / count * 6.0f;

			if ( noise_at ( wedge, 3u, seed ) < 0.7f && away > start )
				extra_over ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, tint, base::least ( edge, ( away - start ) / 40.0f ) );
		}
	}
}

void fx::floor_grid ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float wide = static_cast < float > ( picture.width );
	float tall = static_cast < float > ( picture.height );
	float horizon = values [ 0 ] [ 0 ] / 100.0f * tall;
	float size = base::most ( values [ 1 ] [ 0 ], 0.05f );
	float travel = static_cast < float > ( when.time ) * values [ 2 ] [ 0 ];
	float tint [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	color_put ( tint, values [ 3 ] );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		float below = static_cast < float > ( y ) + 0.5f - horizon;

		if ( below <= 1.0f )
			continue;

		float depth = ( tall - horizon ) / below;
		float fade = base::clamp ( 1.4f - depth * 0.12f, 0.0f, 1.0f );
		float row = depth / size + travel;
		float row_line = base::absolute ( row - base::floor ( row ) - 0.5f ) * 2.0f;
		float row_wide = depth * depth / size / ( tall - horizon ) * 2.5f;

		for ( int32_t x = 0; x < picture.width; x++ ) {
			float column = ( static_cast < float > ( x ) + 0.5f - wide * 0.5f ) * depth / ( wide * 0.25f * size );
			float column_line = base::absolute ( column - base::floor ( column ) - 0.5f ) * 2.0f;
			float column_wide = depth / ( wide * 0.25f * size ) * 2.5f;
			float line = base::most ( base::clamp ( ( row_line - 1.0f ) / base::most ( row_wide, 0.0001f ) + 1.0f, 0.0f, 1.0f ), base::clamp ( ( column_line - 1.0f ) / base::most ( column_wide, 0.0001f ) + 1.0f, 0.0f, 1.0f ) );

			extra_over ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, tint, line * fade );
		}
	}
}

void fx::frame ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float thick = values [ 0 ] [ 0 ];
	float inset = values [ 1 ] [ 0 ];
	float wide = static_cast < float > ( picture.width );
	float tall = static_cast < float > ( picture.height );
	float tint [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	color_put ( tint, values [ 2 ] );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float edge = base::least ( base::least ( px, wide - px ), base::least ( py, tall - py ) ) - inset;

			extra_over ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, tint, base::least ( edge + 0.5f, thick - edge + 0.5f ) );
		}
	}
}

void fx::confetti ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	const float shades [ 5 ] [ 3 ] = { { 0.9f, 0.76f, 0.29f }, { 0.9f, 0.28f, 0.3f }, { 0.24f, 0.48f, 0.84f }, { 0.18f, 0.62f, 0.27f }, { 0.95f, 0.95f, 0.95f } };
	int32_t count = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 0, 1500 );
	float size = base::most ( values [ 1 ] [ 0 ], 2.0f );
	float fall = static_cast < float > ( when.time ) * values [ 2 ] [ 0 ];
	float tall = static_cast < float > ( picture.height ) + size * 4.0f;
	uint32_t seed = when.seed + static_cast < uint32_t > ( values [ 3 ] [ 0 ] );

	for ( int32_t i = 0; i < count; i++ ) {
		uint32_t each = static_cast < uint32_t > ( i );
		float speed = 0.6f + noise_at ( each, 2u, seed ) * 0.8f;
		float drop = noise_at ( each, 3u, seed ) * tall + fall * speed;
		float cy = drop - base::floor ( drop / tall ) * tall - size * 2.0f;
		float sway = static_cast < float > ( when.time ) * 2.0f + static_cast < float > ( i );
		float turn = static_cast < float > ( when.time ) * ( 2.0f + noise_at ( each, 4u, seed ) * 4.0f ) + static_cast < float > ( i );

		sway -= base::floor ( sway / 6.2831853f ) * 6.2831853f;
		turn -= base::floor ( turn / 6.2831853f ) * 6.2831853f;

		float cx = noise_at ( each, 1u, seed ) * static_cast < float > ( picture.width ) + base::sine ( sway ) * size;
		float half_wide = size * 0.5f;
		float half_tall = size * 0.3f * base::absolute ( base::cosine ( turn ) ) + 1.0f;
		const float* shade = shades [ i % 5 ];
		float tint [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

		color_put ( tint, shade );

		for ( int32_t y = base::most ( static_cast < int32_t > ( cy - half_tall - 1.0f ), 0 ); y <= base::least ( static_cast < int32_t > ( cy + half_tall + 1.0f ), picture.height - 1 ); y++ )
			for ( int32_t x = base::most ( static_cast < int32_t > ( cx - half_wide - 1.0f ), 0 ); x <= base::least ( static_cast < int32_t > ( cx + half_wide + 1.0f ), picture.width - 1 ); x++ )
				extra_over ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, tint, base::least ( half_wide - base::absolute ( static_cast < float > ( x ) + 0.5f - cx ) + 0.5f, half_tall - base::absolute ( static_cast < float > ( y ) + 0.5f - cy ) + 0.5f ) );
	}
}

void fx::weave ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float size = base::most ( values [ 0 ] [ 0 ], 2.0f );
	float depth = values [ 1 ] [ 0 ] / 100.0f;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float rgb [ 3 ];

			if ( !color_get ( pixel, rgb ) )
				continue;

			float u = static_cast < float > ( x ) / size;
			float v = static_cast < float > ( y ) / size;
			bool over = ( static_cast < int32_t > ( u ) + static_cast < int32_t > ( v ) ) % 2 == 0;
			float along = over ? u - base::floor ( u ) : v - base::floor ( v );
			float shade = 1.0f - depth * ( 0.5f - base::sine ( along * base::pi ) * 0.5f ) - depth * ( over ? 0.0f : 0.12f );

			for ( int32_t c = 0; c < 3; c++ )
				rgb [ c ] = base::clamp ( rgb [ c ] * shade, 0.0f, 1.0f );

			color_put ( pixel, rgb );
		}
	}
}

void fx::extras_add ( ) {
	with_number ( with_number ( with_number ( catalog_add ( "camera_shake", "Camera shake", "Distort", "Jolts the picture around as if the camera were hand-held or hit.", camera_shake ), "amount", 12.0f, 0.0f, 500.0f, "Furthest jolt in pixels" ), "speed", 8.0f, 0.1f, 60.0f, "Jolts per second" ), "seed", 1.0f, 0.0f, 100000.0f, "Picks a different shake" );
	with_number ( with_number ( with_number ( catalog_add ( "jitter_rows", "Row jitter", "Distort", "Knocks thin rows of the picture sideways, like a bad video signal.", jitter_rows ), "amount", 10.0f, 0.0f, 500.0f, "Furthest a row moves, in pixels" ), "height", 3.0f, 1.0f, 500.0f, "Height of each row in pixels" ), "speed", 12.0f, 0.0f, 120.0f, "Changes per second; 0 holds still" );
	with_number ( with_number ( catalog_add ( "pixel_stretch", "Pixel stretch", "Distort", "Smears one column of the picture out to the edge of the frame.", pixel_stretch ), "line", 60.0f, 0.0f, 100.0f, "Where the smear starts, in percent of the width" ), "right", 1.0f, 0.0f, 1.0f, "1 smears to the right, 0 to the left" );
	with_point ( with_number ( catalog_add ( "mirror_tile", "Mirror tile", "Distort", "Repeats the picture in every direction, flipping each copy so the edges always meet.", mirror_tile ), "scale", 50.0f, 2.0f, 1000.0f, "Size of each copy in percent" ), "offset", 0.0f, 0.0f, "Slides the pattern, in percent of the frame" );
	with_number ( with_number ( catalog_add ( "squeeze", "Squeeze", "Distort", "Stretches or squashes the picture across and down by different amounts.", squeeze ), "across", 100.0f, 1.0f, 1000.0f, "Width in percent" ), "down", 60.0f, 1.0f, 1000.0f, "Height in percent" );
	with_number ( with_number ( with_color ( catalog_add ( "hue_range_shift", "Shift one color", "Color", "Turns one family of colors into another and leaves the rest alone.", hue_range_shift ), "from", 0xE5484D, "A color from the family to change" ), "range", 40.0f, 2.0f, 180.0f, "How wide the family is, in degrees of hue" ), "shift", 120.0f, -360.0f, 360.0f, "How far to turn it, in degrees of hue" );
	with_number ( catalog_add ( "channel_swap", "Swap channels", "Color", "Reorders red, green and blue.", channel_swap ), "order", 2.0f, 0.0f, 5.0f, "0 RGB, 1 RBG, 2 GRB, 3 GBR, 4 BRG, 5 BGR" );
	with_number ( with_number ( with_color ( catalog_add ( "shadow_tint", "Tint shadows", "Color", "Washes a color into the dark parts of the picture only.", shadow_tint ), "color", 0x1F4E79, "Color for the shadows" ), "amount", 70.0f, 0.0f, 100.0f, "Strength in percent" ), "range", 45.0f, 1.0f, 100.0f, "How bright a tone still counts as shadow, in percent" );
	with_color ( with_color ( with_number ( catalog_add ( "hatch", "Cross-hatch", "Stylize", "Shades the picture with crossing pen lines, denser where it is darker.", hatch ), "spacing", 8.0f, 2.0f, 200.0f, "Distance between lines in pixels" ), "paper", 0xF4F1EA, "Paper color" ), "ink", 0x1B1D21, "Ink color" );
	with_color ( with_color ( with_number ( catalog_add ( "line_screen", "Line screen", "Stylize", "Redraws the picture as level lines that swell where it is darker, like an engraving.", line_screen ), "spacing", 8.0f, 2.0f, 200.0f, "Distance between lines in pixels" ), "paper", 0xF4F1EA, "Paper color" ), "ink", 0x1B1D21, "Ink color" );
	with_number ( with_number ( with_color ( catalog_add ( "neon_edges", "Neon edges", "Stylize", "Keeps only the outlines and lights them up like neon tubing.", neon_edges ), "color", 0x39E0FF, "Color of the light" ), "strength", 100.0f, 0.0f, 1000.0f, "How readily an edge lights up, in percent" ), "glow", 6.0f, 0.0f, 200.0f, "Size of the glow in pixels" );
	with_number ( with_number ( with_number ( catalog_add ( "tiles_shuffle", "Shifted tiles", "Stylize", "Cuts the picture into squares and nudges each one out of place.", tiles_shuffle ), "size", 48.0f, 4.0f, 2000.0f, "Tile size in pixels" ), "amount", 14.0f, 0.0f, 1000.0f, "Furthest a tile moves, in pixels" ), "seed", 1.0f, 0.0f, 100000.0f, "Picks a different arrangement" );
	with_number ( with_number ( with_number ( with_number ( catalog_add ( "rain", "Rain", "Generate", "Falling streaks of rain over the picture.", rain ), "amount", 50.0f, 0.0f, 100.0f, "How heavy the rain is, in percent" ), "length", 14.0f, 2.0f, 400.0f, "Length of the streaks in pixels" ), "slant", 15.0f, -200.0f, 200.0f, "How far the rain leans, in percent" ), "speed", 1400.0f, 0.0f, 20000.0f, "Fall speed in pixels per second" );
	with_number ( with_number ( with_number ( catalog_add ( "snow", "Snow", "Generate", "Drifting snowflakes at three depths over the picture.", snow ), "amount", 40.0f, 0.0f, 100.0f, "How heavy the snow is, in percent" ), "size", 5.0f, 1.0f, 200.0f, "Size of the nearest flakes in pixels" ), "speed", 90.0f, 0.0f, 5000.0f, "Fall speed in pixels per second" );
	with_number ( with_color ( with_number ( with_number ( with_number ( catalog_add ( "bokeh", "Bokeh lights", "Generate", "Soft discs of light scattered over the picture, like out-of-focus lamps.", bokeh ), "count", 40.0f, 0.0f, 400.0f, "Number of lights" ), "size", 60.0f, 2.0f, 2000.0f, "Size of a typical light in pixels" ), "brightness", 60.0f, 0.0f, 400.0f, "Brightness in percent" ), "color", 0xFFD9A0, "Color of the lights" ), "seed", 1.0f, 0.0f, 100000.0f, "Picks a different arrangement" );
	with_number ( with_color ( with_number ( with_number ( with_point ( catalog_add ( "speed_lines", "Speed lines", "Generate", "Comic-style lines rushing in toward a point, leaving the middle clear.", speed_lines ), "center", 50.0f, 50.0f, "Point the lines aim at, in percent" ), "count", 90.0f, 4.0f, 2000.0f, "Number of lines around the frame" ), "clear", 45.0f, 0.0f, 300.0f, "Size of the clear middle, in percent" ), "color", 0xFFFFFF, "Line color" ), "speed", 12.0f, 0.0f, 120.0f, "Changes per second; 0 holds still" );
	with_color ( with_number ( with_number ( with_number ( catalog_add ( "floor_grid", "Floor grid", "Generate", "A glowing grid floor running off to a horizon, the retro computer look.", floor_grid ), "horizon", 55.0f, 0.0f, 99.0f, "Height of the horizon, in percent from the top" ), "size", 0.5f, 0.05f, 20.0f, "Size of the grid squares" ), "speed", 1.0f, -50.0f, 50.0f, "How fast the floor rolls toward the viewer" ), "color", 0xFF4FD8, "Line color" );
	with_color ( with_number ( with_number ( catalog_add ( "frame", "Frame", "Generate", "A plain border drawn inside the edge of the frame.", frame ), "thickness", 12.0f, 0.0f, 2000.0f, "Thickness in pixels" ), "inset", 40.0f, 0.0f, 4000.0f, "Distance in from the edge, in pixels" ), "color", 0xFFFFFF, "Border color" );
	with_number ( with_number ( with_number ( with_number ( catalog_add ( "confetti", "Confetti", "Generate", "Paper confetti tumbling down over the picture.", confetti ), "count", 300.0f, 0.0f, 1500.0f, "Number of pieces" ), "size", 18.0f, 2.0f, 400.0f, "Size of a piece in pixels" ), "speed", 260.0f, 0.0f, 5000.0f, "Fall speed in pixels per second" ), "seed", 1.0f, 0.0f, 100000.0f, "Picks a different scatter" );
	with_number ( with_number ( catalog_add ( "weave", "Weave", "Stylize", "Gives the picture the over-and-under texture of woven cloth.", weave ), "size", 12.0f, 2.0f, 400.0f, "Width of a thread in pixels" ), "depth", 40.0f, 0.0f, 100.0f, "How deep the weave looks, in percent" );
}