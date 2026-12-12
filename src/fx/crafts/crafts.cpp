#include "fx/crafts/crafts.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

float fx::craft_light ( const float* pixel ) {
	return pixel [ 0 ] * 0.2126f + pixel [ 1 ] * 0.7152f + pixel [ 2 ] * 0.0722f;
}

void fx::craft_point ( int32_t column, int32_t row, uint32_t seed, float size, float& x, float& y ) {
	x = ( static_cast < float > ( column ) + noise_at ( static_cast < uint32_t > ( column ), static_cast < uint32_t > ( row ), seed ) ) * size;
	y = ( static_cast < float > ( row ) + noise_at ( static_cast < uint32_t > ( column ), static_cast < uint32_t > ( row ), seed + 17u ) ) * size;
}

void fx::craft_nearest ( float x, float y, uint32_t seed, float size, float& point_x, float& point_y, float& first, float& second ) {
	int32_t column = static_cast < int32_t > ( base::floor ( x / size ) );
	int32_t row = static_cast < int32_t > ( base::floor ( y / size ) );

	first = 1.0e12f;
	second = 1.0e12f;

	for ( int32_t dy = -1; dy <= 1; dy++ ) {
		for ( int32_t dx = -1; dx <= 1; dx++ ) {
			float px = 0.0f;
			float py = 0.0f;

			craft_point ( column + dx, row + dy, seed, size, px, py );

			float away = base::root ( ( px - x ) * ( px - x ) + ( py - y ) * ( py - y ) );

			if ( away < first ) {
				second = first;
				first = away;
				point_x = px;
				point_y = py;
			} else if ( away < second ) {
				second = away;
			}
		}
	}
}

void fx::craft_lit ( float* pixel, const float* added ) {
	for ( int32_t c = 0; c < 3; c++ )
		pixel [ c ] = base::clamp ( pixel [ c ] + added [ c ], 0.0f, 1.0f );

	pixel [ 3 ] = base::clamp ( base::most ( pixel [ 3 ], base::most ( pixel [ 0 ], base::most ( pixel [ 1 ], pixel [ 2 ] ) ) ), 0.0f, 1.0f );
}

void fx::bilateral_run ( draw::canvas& picture, int32_t radius, float tolerance ) {
	draw::canvas source;
	int32_t stride = base::most ( radius / 4, 1 );
	float sharp = 1.0f / ( 2.0f * tolerance * tolerance );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			const float* here = source.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float sum [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
			float weight = 0.0f;

			for ( int32_t dy = -radius; dy <= radius; dy += stride ) {
				for ( int32_t dx = -radius; dx <= radius; dx += stride ) {
					int32_t sx = base::clamp ( x + dx, 0, picture.width - 1 );
					int32_t sy = base::clamp ( y + dy, 0, picture.height - 1 );
					const float* other = source.rgba.data ( ) + ( sy * picture.width + sx ) * 4;
					float gap = 0.0f;

					for ( int32_t c = 0; c < 4; c++ )
						gap += ( other [ c ] - here [ c ] ) * ( other [ c ] - here [ c ] );

					float share = base::exponent ( -gap * sharp );

					for ( int32_t c = 0; c < 4; c++ )
						sum [ c ] += other [ c ] * share;

					weight += share;
				}
			}

			for ( int32_t c = 0; c < 4; c++ )
				picture.rgba [ ( y * picture.width + x ) * 4 + c ] = sum [ c ] / weight;
		}
	}
}

void fx::bilateral_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t radius = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 0, 64 );

	if ( radius > 0 )
		bilateral_run ( picture, radius, base::most ( values [ 1 ] [ 0 ] / 100.0f, 0.005f ) );
}

void fx::lens_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	int32_t radius = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 0, 96 );
	int32_t stride = base::most ( radius / 6, 1 );
	float boost = values [ 1 ] [ 0 ] / 100.0f * 8.0f;

	if ( radius < 1 )
		return;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float sum [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
			float weight = 0.0f;

			for ( int32_t dy = -radius; dy <= radius; dy += stride ) {
				for ( int32_t dx = -radius; dx <= radius; dx += stride ) {
					if ( dx * dx + dy * dy > radius * radius )
						continue;

					const float* other = source.rgba.data ( ) + ( base::clamp ( y + dy, 0, picture.height - 1 ) * picture.width + base::clamp ( x + dx, 0, picture.width - 1 ) ) * 4;
					float light = craft_light ( other );
					float share = 1.0f + boost * light * light * light * light;

					for ( int32_t c = 0; c < 4; c++ )
						sum [ c ] += other [ c ] * share;

					weight += share;
				}
			}

			for ( int32_t c = 0; c < 4; c++ )
				picture.rgba [ ( y * picture.width + x ) * 4 + c ] = sum [ c ] / weight;
		}
	}
}

void fx::denoise ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 0 ] [ 0 ] / 100.0f;

	if ( amount > 0.0f )
		bilateral_run ( picture, 3, 0.01f + amount * 0.14f );
}

void fx::film_grain ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 0 ] [ 0 ] / 100.0f;
	float size = base::most ( values [ 1 ] [ 0 ], 0.25f );
	bool tinted = values [ 2 ] [ 0 ] >= 0.5f;
	uint32_t seed = when.seed + ( values [ 3 ] [ 0 ] >= 0.5f ? static_cast < uint32_t > ( when.time * 24.0 + 0.5 ) * 7919u : 0u );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float rgb [ 3 ];

			if ( !color_get ( pixel, rgb ) )
				continue;

			uint32_t gx = static_cast < uint32_t > ( static_cast < float > ( x ) / size );
			uint32_t gy = static_cast < uint32_t > ( static_cast < float > ( y ) / size );
			float light = base::clamp ( luma_of ( rgb ), 0.0f, 1.0f );
			float mask = 0.35f + 2.6f * light * ( 1.0f - light );

			for ( int32_t c = 0; c < 3; c++ ) {
				float grain = noise_at ( gx, gy, seed + ( tinted ? static_cast < uint32_t > ( c ) * 101u : 0u ) ) - 0.5f;

				rgb [ c ] = base::clamp ( rgb [ c ] + grain * amount * mask, 0.0f, 1.0f );
			}

			color_put ( pixel, rgb );
		}
	}
}

void fx::lens_flare ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float wide = static_cast < float > ( picture.width );
	float tall = static_cast < float > ( picture.height );
	float sun_x = values [ 0 ] [ 0 ] / 100.0f * wide;
	float sun_y = values [ 0 ] [ 1 ] / 100.0f * tall;
	float power = values [ 1 ] [ 0 ] / 100.0f;
	float reach = base::most ( wide, tall ) * base::most ( values [ 2 ] [ 0 ], 1.0f ) / 100.0f;
	float tint [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	const float spots [ 5 ] = { -0.45f, 0.35f, 0.7f, 1.2f, 1.6f };
	const float sizes [ 5 ] = { 0.10f, 0.05f, 0.16f, 0.08f, 0.22f };
	const float glow [ 5 ] = { 0.22f, 0.3f, 0.12f, 0.25f, 0.1f };

	color_put ( tint, values [ 3 ] );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float dx = px - sun_x;
			float dy = py - sun_y;
			float away = base::root ( dx * dx + dy * dy ) / reach;
			float core = base::exponent ( -away * away * 60.0f ) * 1.4f + base::exponent ( -away * 6.0f ) * 0.45f;
			float streak = base::exponent ( -base::absolute ( dy ) / ( reach * 0.012f ) ) * base::exponent ( -base::absolute ( dx ) / ( reach * 0.9f ) ) * 0.6f;
			float added [ 3 ];
			float total = core + streak;

			for ( int32_t i = 0; i < 5; i++ ) {
				float gx = sun_x + ( wide * 0.5f - sun_x ) * 2.0f * spots [ i ];
				float gy = sun_y + ( tall * 0.5f - sun_y ) * 2.0f * spots [ i ];
				float span = base::root ( ( px - gx ) * ( px - gx ) + ( py - gy ) * ( py - gy ) ) / ( reach * sizes [ i ] );

				total += span < 1.0f ? glow [ i ] * ( 0.4f + 0.6f * span * span ) * base::clamp ( ( 1.0f - span ) * 12.0f, 0.0f, 1.0f ) : 0.0f;
			}

			for ( int32_t c = 0; c < 3; c++ )
				added [ c ] = total * power * ( 0.35f + 0.65f * tint [ c ] );

			craft_lit ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, added );
		}
	}
}

void fx::texturize ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float size = base::most ( values [ 0 ] [ 0 ], 0.5f );
	float depth = values [ 1 ] [ 0 ] / 100.0f * 3.0f;
	float angle = values [ 2 ] [ 0 ] * base::pi / 180.0f;
	float step_x = base::cosine ( angle ) * 0.5f;
	float step_y = base::sine ( angle ) * 0.5f;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float rgb [ 3 ];

			if ( !color_get ( pixel, rgb ) )
				continue;

			float fx_at = static_cast < float > ( x ) / size;
			float fy_at = static_cast < float > ( y ) / size;
			float lift = noise_smooth ( fx_at + step_x, fy_at + step_y, 0.0f, when.seed + 5u ) - noise_smooth ( fx_at - step_x, fy_at - step_y, 0.0f, when.seed + 5u );

			for ( int32_t c = 0; c < 3; c++ )
				rgb [ c ] = base::clamp ( rgb [ c ] * ( 1.0f + lift * depth ), 0.0f, 1.0f );

			color_put ( pixel, rgb );
		}
	}
}

void fx::oil_paint ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	int32_t radius = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 0, 24 );

	if ( radius < 1 )
		return;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float best = 1.0e12f;
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t corner = 0; corner < 4; corner++ ) {
				int32_t x0 = corner & 1 ? x : x - radius;
				int32_t y0 = corner & 2 ? y : y - radius;
				float sum [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
				float light = 0.0f;
				float squares = 0.0f;
				float count = static_cast < float > ( ( radius + 1 ) * ( radius + 1 ) );

				for ( int32_t sy = y0; sy <= y0 + radius; sy++ ) {
					for ( int32_t sx = x0; sx <= x0 + radius; sx++ ) {
						const float* other = source.rgba.data ( ) + ( base::clamp ( sy, 0, picture.height - 1 ) * picture.width + base::clamp ( sx, 0, picture.width - 1 ) ) * 4;
						float seen = craft_light ( other );

						for ( int32_t c = 0; c < 4; c++ )
							sum [ c ] += other [ c ];

						light += seen;
						squares += seen * seen;
					}
				}

				float spread = squares / count - ( light / count ) * ( light / count );

				if ( spread >= best - 0.000001f )
					continue;

				best = spread;

				for ( int32_t c = 0; c < 4; c++ )
					out [ c ] = sum [ c ] / count;
			}
		}
	}
}

void fx::crystallize ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float size = base::most ( values [ 0 ] [ 0 ], 2.0f );
	uint32_t seed = when.seed + static_cast < uint32_t > ( values [ 1 ] [ 0 ] );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = 0.0f;
			float py = 0.0f;
			float first = 0.0f;
			float second = 0.0f;

			craft_nearest ( static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, seed, size, px, py, first, second );
			draw::canvas_sample ( source, base::clamp ( px, 1.0f, static_cast < float > ( picture.width ) - 1.0f ), base::clamp ( py, 1.0f, static_cast < float > ( picture.height ) - 1.0f ), picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::pointillize ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float size = base::most ( values [ 0 ] [ 0 ], 2.0f );
	float paper [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	color_put ( paper, values [ 1 ] );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float seen [ 4 ];
			float px = 0.0f;
			float py = 0.0f;
			float first = 0.0f;
			float second = 0.0f;
			float cover = out [ 3 ];

			craft_nearest ( static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, when.seed + 3u, size, px, py, first, second );
			draw::canvas_sample ( source, base::clamp ( px, 1.0f, static_cast < float > ( picture.width ) - 1.0f ), base::clamp ( py, 1.0f, static_cast < float > ( picture.height ) - 1.0f ), seen );

			float dot = base::clamp ( ( size * 0.42f - first ) + 0.5f, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 4; c++ )
				out [ c ] = seen [ c ] * dot + paper [ c ] * cover * ( 1.0f - dot * seen [ 3 ] );

			out [ 3 ] = base::clamp ( out [ 3 ], 0.0f, 1.0f );
		}
	}
}

void fx::stained_glass ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float size = base::most ( values [ 0 ] [ 0 ], 4.0f );
	float border = values [ 1 ] [ 0 ];
	float lead [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	color_put ( lead, values [ 2 ] );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float px = 0.0f;
			float py = 0.0f;
			float first = 0.0f;
			float second = 0.0f;

			craft_nearest ( static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, when.seed + 9u, size, px, py, first, second );
			draw::canvas_sample ( source, base::clamp ( px, 1.0f, static_cast < float > ( picture.width ) - 1.0f ), base::clamp ( py, 1.0f, static_cast < float > ( picture.height ) - 1.0f ), out );

			float edge = base::clamp ( ( border - ( second - first ) ) * 0.5f + 0.5f, 0.0f, 1.0f ) * out [ 3 ];

			for ( int32_t c = 0; c < 3; c++ )
				out [ c ] = out [ c ] * ( 1.0f - edge ) + lead [ c ] * edge * out [ 3 ];
		}
	}
}

void fx::sketch ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float strength = values [ 0 ] [ 0 ] / 100.0f * 6.0f;
	float paper [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	float ink [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	color_put ( paper, values [ 1 ] );
	color_put ( ink, values [ 2 ] );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float around [ 9 ];

			for ( int32_t i = 0; i < 9; i++ )
				around [ i ] = craft_light ( source.rgba.data ( ) + ( base::clamp ( y + i / 3 - 1, 0, picture.height - 1 ) * picture.width + base::clamp ( x + i % 3 - 1, 0, picture.width - 1 ) ) * 4 );

			float across = around [ 2 ] + 2.0f * around [ 5 ] + around [ 8 ] - around [ 0 ] - 2.0f * around [ 3 ] - around [ 6 ];
			float down = around [ 6 ] + 2.0f * around [ 7 ] + around [ 8 ] - around [ 0 ] - 2.0f * around [ 1 ] - around [ 2 ];
			float line = base::clamp ( base::root ( across * across + down * down ) * strength, 0.0f, 1.0f );
			float cover = out [ 3 ];

			for ( int32_t c = 0; c < 3; c++ )
				out [ c ] = ( paper [ c ] * ( 1.0f - line ) + ink [ c ] * line ) * cover;
		}
	}
}

void fx::displacement_map ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			const float* here = source.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float push = here [ 3 ] > 0.0f ? craft_light ( here ) / here [ 3 ] - 0.5f : 0.0f;

			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f + push * values [ 0 ] [ 0 ], static_cast < float > ( y ) + 0.5f + push * values [ 1 ] [ 0 ], picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::glass ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	draw::canvas bumps;
	float amount = values [ 0 ] [ 0 ] * 12.0f;

	copy_canvas ( picture, source );
	copy_canvas ( picture, bumps );

	if ( values [ 1 ] [ 0 ] > 0.25f )
		blur_canvas ( bumps, values [ 1 ] [ 0 ], values [ 1 ] [ 0 ] );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float left = craft_light ( bumps.rgba.data ( ) + ( y * picture.width + base::most ( x - 1, 0 ) ) * 4 );
			float right = craft_light ( bumps.rgba.data ( ) + ( y * picture.width + base::least ( x + 1, picture.width - 1 ) ) * 4 );
			float up = craft_light ( bumps.rgba.data ( ) + ( base::most ( y - 1, 0 ) * picture.width + x ) * 4 );
			float below = craft_light ( bumps.rgba.data ( ) + ( base::least ( y + 1, picture.height - 1 ) * picture.width + x ) * 4 );

			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f + ( right - left ) * amount, static_cast < float > ( y ) + 0.5f + ( below - up ) * amount, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::light_rays ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float cx = values [ 0 ] [ 0 ] / 100.0f * static_cast < float > ( picture.width );
	float cy = values [ 0 ] [ 1 ] / 100.0f * static_cast < float > ( picture.height );
	float length = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float line = values [ 2 ] [ 0 ] / 100.0f;
	float power = values [ 3 ] [ 0 ] / 100.0f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float added [ 3 ] = { 0.0f, 0.0f, 0.0f };

			for ( int32_t i = 0; i < 24; i++ ) {
				float along = static_cast < float > ( i ) / 24.0f * length;
				float seen [ 4 ];

				draw::canvas_sample ( source, px + ( cx - px ) * along, py + ( cy - py ) * along, seen );

				float bright = base::clamp ( ( craft_light ( seen ) - line ) / base::most ( 1.0f - line, 0.01f ), 0.0f, 1.0f ) * ( 1.0f - static_cast < float > ( i ) / 24.0f );

				for ( int32_t c = 0; c < 3; c++ )
					added [ c ] += seen [ c ] * bright * power / 8.0f;
			}

			craft_lit ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, added );
		}
	}
}

void fx::light_sweep ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float wide = static_cast < float > ( picture.width );
	float angle = values [ 1 ] [ 0 ] * base::pi / 180.0f;
	float across_x = base::cosine ( angle );
	float across_y = base::sine ( angle );
	float center = ( values [ 0 ] [ 0 ] / 100.0f * 1.6f - 0.3f ) * wide;
	float band = base::most ( values [ 2 ] [ 0 ] / 100.0f * wide, 1.0f );
	float power = values [ 3 ] [ 0 ] / 100.0f;
	float tint [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	color_put ( tint, values [ 4 ] );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float along = ( static_cast < float > ( x ) + 0.5f ) * across_x + ( static_cast < float > ( y ) + 0.5f - static_cast < float > ( picture.height ) * 0.5f ) * across_y;
			float away = base::absolute ( along - center ) / band;
			float shine = away < 1.0f ? ( 1.0f - away ) * ( 1.0f - away ) * power * pixel [ 3 ] : 0.0f;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::least ( pixel [ c ] + tint [ c ] * shine, pixel [ 3 ] );
		}
	}
}

void fx::crafts_add ( ) {
	with_number ( with_number ( catalog_add ( "bilateral_blur", "Surface blur", "Blur", "Smooths flat areas and leaves edges sharp, the way skin retouching does.", bilateral_blur ), "radius", 8.0f, 0.0f, 64.0f, "How far the smoothing reaches, in pixels" ), "tolerance", 12.0f, 0.5f, 100.0f, "How different a neighbor may be and still be blended in, in percent" );
	with_number ( with_number ( catalog_add ( "lens_blur", "Lens blur", "Blur", "Blurs like an out-of-focus lens, with round, bright highlights.", lens_blur ), "radius", 12.0f, 0.0f, 96.0f, "Size of the blur disc in pixels" ), "highlights", 40.0f, 0.0f, 100.0f, "How much bright spots bloom into discs, in percent" );
	with_number ( catalog_add ( "denoise", "Remove noise", "Noise", "Calms grain and speckle while keeping edges.", denoise ), "amount", 50.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( with_number ( with_number ( with_number ( catalog_add ( "film_grain", "Film grain", "Noise", "Grain that sits in the midtones and stays out of pure black and white, like film.", film_grain ), "amount", 18.0f, 0.0f, 100.0f, "Strength in percent" ), "size", 1.5f, 0.25f, 32.0f, "Size of each grain in pixels" ), "colored", 0.0f, 0.0f, 1.0f, "1 gives each color its own grain" ), "moving", 1.0f, 0.0f, 1.0f, "1 changes the grain on every frame" );
	with_color ( with_number ( with_number ( with_point ( catalog_add ( "lens_flare", "Lens flare", "Generate", "A bright light source with a streak and a line of ghosts crossing the frame.", lens_flare ), "center", 28.0f, 28.0f, "Where the light is, in percent of width and height" ), "brightness", 100.0f, 0.0f, 400.0f, "Strength in percent" ), "size", 50.0f, 1.0f, 400.0f, "Size of the flare in percent of the frame" ), "color", 0xFFE2B0, "Tint of the light" );
	with_number ( with_number ( with_number ( catalog_add ( "texturize", "Texturize", "Stylize", "Presses a paper or canvas grain into the picture with light from one side.", texturize ), "size", 3.0f, 0.5f, 400.0f, "Size of the grain in pixels" ), "depth", 40.0f, 0.0f, 400.0f, "How deep the grain looks, in percent" ), "angle", 135.0f, -3600.0f, 3600.0f, "Direction the light comes from, in degrees" );
	with_number ( catalog_add ( "oil_paint", "Oil paint", "Stylize", "Flattens detail into dabs of even color with crisp edges, like thick paint.", oil_paint ), "radius", 4.0f, 0.0f, 24.0f, "Size of the dabs in pixels" );
	with_number ( with_number ( catalog_add ( "crystallize", "Crystallize", "Stylize", "Breaks the picture into flat, irregular facets.", crystallize ), "size", 36.0f, 2.0f, 2000.0f, "Size of the facets in pixels" ), "seed", 1.0f, 0.0f, 100000.0f, "Picks a different arrangement" );
	with_color ( with_number ( catalog_add ( "pointillize", "Pointillize", "Stylize", "Rebuilds the picture from dots of color on paper.", pointillize ), "size", 14.0f, 2.0f, 2000.0f, "Spacing of the dots in pixels" ), "paper", 0xF4F1EA, "Color between the dots" );
	with_color ( with_number ( with_number ( catalog_add ( "stained_glass", "Stained glass", "Stylize", "Flat panes of color held in dark leading.", stained_glass ), "size", 48.0f, 4.0f, 2000.0f, "Size of the panes in pixels" ), "border", 3.0f, 0.0f, 100.0f, "Thickness of the leading in pixels" ), "lead", 0x15171A, "Color of the leading" );
	with_color ( with_color ( with_number ( catalog_add ( "sketch", "Sketch", "Stylize", "Draws the outlines of the picture in ink on paper.", sketch ), "strength", 100.0f, 0.0f, 1000.0f, "How readily a line is drawn, in percent" ), "paper", 0xF4F1EA, "Paper color" ), "ink", 0x2A2A2A, "Ink color" );
	with_number ( with_number ( catalog_add ( "displacement_map", "Displace by brightness", "Distort", "Pushes each pixel sideways and up or down by how bright it is.", displacement_map ), "across", 24.0f, -2000.0f, 2000.0f, "Furthest push left or right in pixels" ), "down", 0.0f, -2000.0f, 2000.0f, "Furthest push up or down in pixels" );
	with_number ( with_number ( catalog_add ( "glass", "Glass", "Distort", "Bends the picture as if seen through glass shaped by its own light and dark.", glass ), "amount", 20.0f, -400.0f, 400.0f, "Strength of the bending" ), "softness", 3.0f, 0.0f, 200.0f, "Smooths the glass surface, in pixels" );
	with_number ( with_number ( with_number ( with_point ( catalog_add ( "light_rays", "Light rays", "Generate", "Streams light outward from the bright parts of the picture, away from a point.", light_rays ), "center", 50.0f, 30.0f, "Where the rays come from, in percent of width and height" ), "length", 45.0f, 0.0f, 100.0f, "How far the rays reach, in percent" ), "threshold", 55.0f, 0.0f, 99.0f, "Only parts brighter than this throw rays, in percent" ), "strength", 100.0f, 0.0f, 400.0f, "Brightness of the rays in percent" );
	with_color ( with_number ( with_number ( with_number ( with_number ( catalog_add ( "light_sweep", "Light sweep", "Generate", "A band of light that can be animated across a logo or title.", light_sweep ), "position", 50.0f, 0.0f, 100.0f, "Where the band is, from one side of the frame to the other, in percent" ), "angle", 20.0f, -3600.0f, 3600.0f, "Lean of the band in degrees" ), "width", 10.0f, 0.5f, 100.0f, "Width of the band in percent of the frame" ), "strength", 70.0f, 0.0f, 400.0f, "Brightness in percent" ), "color", 0xFFFFFF, "Color of the light" );
}