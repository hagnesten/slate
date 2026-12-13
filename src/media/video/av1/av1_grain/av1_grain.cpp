#include "media/video/av1/av1_grain/av1_grain.h"
#include "media/video/av1/av1_tables/av1_tables.h"
#include "base/math/math.h"

int32_t media::av1_grain_random ( av1_grain_state& state, int32_t bits ) {
	uint32_t r = state.random;
	uint32_t bit = ( ( r >> 0 ) ^ ( r >> 1 ) ^ ( r >> 3 ) ^ ( r >> 12 ) ) & 1;

	r = ( ( r >> 1 ) | ( bit << 15 ) ) & 0xffff;
	state.random = r;

	return static_cast < int32_t > ( ( r >> ( 16 - bits ) ) & ( ( 1u << bits ) - 1 ) );
}

void media::av1_grain_generate ( av1_grain_state& state, const av1_film_grain& grain, int32_t depth, int32_t sub_x, int32_t sub_y, bool mono ) {
	int32_t shift = 12 - depth + grain.grain_scale_shift;
	int32_t lag = grain.ar_lag;

	state.random = static_cast < uint32_t > ( grain.seed );

	for ( int32_t y = 0; y < 73; y++ ) {
		for ( int32_t x = 0; x < 82; x++ ) {
			int32_t g = grain.num_y > 0 ? av1_gaussian_sequence [ av1_grain_random ( state, 11 ) ] : 0;

			state.luma [ y ] [ x ] = shift ? ( g + ( 1 << ( shift - 1 ) ) ) >> shift : g;
		}
	}

	int32_t ar_shift = grain.ar_shift;
	int32_t round = 1 << ( ar_shift - 1 );

	for ( int32_t y = 3; y < 73; y++ ) {
		for ( int32_t x = 3; x < 82 - 3; x++ ) {
			int32_t sum = 0;
			int32_t pos = 0;

			for ( int32_t dr = -lag; dr <= 0; dr++ ) {
				for ( int32_t dc = -lag; dc <= lag; dc++ ) {
					if ( dr == 0 && dc == 0 )
						break;

					sum += state.luma [ y + dr ] [ x + dc ] * grain.ar_y [ pos ];
					pos++;
				}
			}

			state.luma [ y ] [ x ] = base::clamp ( state.luma [ y ] [ x ] + ( ( sum + round ) >> ar_shift ), state.low, state.high );
		}
	}

	if ( mono )
		return;

	int32_t chroma_w = sub_x ? 44 : 82;
	int32_t chroma_h = sub_y ? 38 : 73;
	bool use_cb = grain.num_cb > 0 || grain.chroma_from_luma;
	bool use_cr = grain.num_cr > 0 || grain.chroma_from_luma;

	state.random = static_cast < uint32_t > ( grain.seed ^ 0xb524 );

	for ( int32_t y = 0; y < chroma_h; y++ ) {
		for ( int32_t x = 0; x < chroma_w; x++ ) {
			int32_t g = use_cb ? av1_gaussian_sequence [ av1_grain_random ( state, 11 ) ] : 0;

			state.cb [ y ] [ x ] = shift ? ( g + ( 1 << ( shift - 1 ) ) ) >> shift : g;
		}
	}

	state.random = static_cast < uint32_t > ( grain.seed ^ 0x49d8 );

	for ( int32_t y = 0; y < chroma_h; y++ ) {
		for ( int32_t x = 0; x < chroma_w; x++ ) {
			int32_t g = use_cr ? av1_gaussian_sequence [ av1_grain_random ( state, 11 ) ] : 0;

			state.cr [ y ] [ x ] = shift ? ( g + ( 1 << ( shift - 1 ) ) ) >> shift : g;
		}
	}

	for ( int32_t y = 3; y < chroma_h; y++ ) {
		for ( int32_t x = 3; x < chroma_w - 3; x++ ) {
			int32_t sum0 = 0;
			int32_t sum1 = 0;
			int32_t pos = 0;

			for ( int32_t dr = -lag; dr <= 0; dr++ ) {
				for ( int32_t dc = -lag; dc <= lag; dc++ ) {
					int32_t c0 = grain.ar_cb [ pos ];
					int32_t c1 = grain.ar_cr [ pos ];

					if ( dr == 0 && dc == 0 ) {
						if ( grain.num_y > 0 ) {
							int32_t luma = 0;
							int32_t luma_x = ( ( x - 3 ) << sub_x ) + 3;
							int32_t luma_y = ( ( y - 3 ) << sub_y ) + 3;

							for ( int32_t i = 0; i <= sub_y; i++ )
								for ( int32_t j = 0; j <= sub_x; j++ )
									luma += state.luma [ luma_y + i ] [ luma_x + j ];

							int32_t bits = sub_x + sub_y;

							luma = bits ? ( luma + ( 1 << ( bits - 1 ) ) ) >> bits : luma;
							sum0 += luma * c0;
							sum1 += luma * c1;
						}

						break;
					}

					sum0 += c0 * state.cb [ y + dr ] [ x + dc ];
					sum1 += c1 * state.cr [ y + dr ] [ x + dc ];
					pos++;
				}
			}

			if ( use_cb )
				state.cb [ y ] [ x ] = base::clamp ( state.cb [ y ] [ x ] + ( ( sum0 + round ) >> ar_shift ), state.low, state.high );

			if ( use_cr )
				state.cr [ y ] [ x ] = base::clamp ( state.cr [ y ] [ x ] + ( ( sum1 + round ) >> ar_shift ), state.low, state.high );
		}
	}
}

void media::av1_grain_scaling ( int32_t* lut, const int32_t* values, const int32_t* scaling, int32_t count ) {
	for ( int32_t i = 0; i < 256; i++ )
		lut [ i ] = 0;

	if ( count == 0 )
		return;

	for ( int32_t i = 0; i < values [ 0 ]; i++ )
		lut [ i ] = scaling [ 0 ];

	for ( int32_t point = 0; point < count - 1; point++ ) {
		int32_t delta_y = scaling [ point + 1 ] - scaling [ point ];
		int32_t delta_x = values [ point + 1 ] - values [ point ];

		if ( delta_x <= 0 )
			continue;

		int64_t delta = static_cast < int64_t > ( delta_y ) * ( ( 65536 + ( delta_x >> 1 ) ) / delta_x );

		for ( int32_t x = 0; x < delta_x; x++ )
			lut [ values [ point ] + x ] = scaling [ point ] + static_cast < int32_t > ( ( x * delta + 32768 ) >> 16 );
	}

	for ( int32_t i = values [ count - 1 ]; i < 256; i++ )
		lut [ i ] = scaling [ count - 1 ];
}

int32_t media::av1_grain_scale ( const int32_t* lut, int32_t index, int32_t depth ) {
	int32_t shift = depth - 8;
	int32_t x = index >> shift;

	if ( shift == 0 || x == 255 )
		return lut [ x ];

	int32_t remainder = index - ( x << shift );

	return lut [ x ] + ( ( ( lut [ x + 1 ] - lut [ x ] ) * remainder + ( 1 << ( shift - 1 ) ) ) >> shift );
}

void media::av1_apply_grain ( av1_decoder& decoder, const av1_frame& source, av1_frame& target ) {
	const av1_film_grain& grain = decoder.header.grain;
	av1_grain_state& state = decoder.grain_state;
	int32_t depth = source.depth;
	int32_t sub_x = source.sub_x;
	int32_t sub_y = source.sub_y;
	bool mono = source.mono;
	int32_t planes = mono ? 1 : 3;
	int32_t w = source.upscaled_width;
	int32_t h = source.height;
	int32_t center = 128 << ( depth - 8 );

	state.low = -center;
	state.high = ( 256 << ( depth - 8 ) ) - 1 - center;
	av1_grain_generate ( state, grain, depth, sub_x, sub_y, mono );
	av1_grain_scaling ( state.lut [ 0 ], grain.y_value, grain.y_scaling, grain.num_y );

	if ( grain.chroma_from_luma ) {
		av1_grain_scaling ( state.lut [ 1 ], grain.y_value, grain.y_scaling, grain.num_y );
		av1_grain_scaling ( state.lut [ 2 ], grain.y_value, grain.y_scaling, grain.num_y );
	} else {
		av1_grain_scaling ( state.lut [ 1 ], grain.cb_value, grain.cb_scaling, grain.num_cb );
		av1_grain_scaling ( state.lut [ 2 ], grain.cr_value, grain.cr_scaling, grain.num_cr );
	}

	int32_t stripe_count = ( ( h + 1 ) / 2 + 15 ) / 16;
	int32_t stripe_w = w + 64;
	int32_t stripe_rows = 34;

	for ( int32_t plane = 0; plane < planes; plane++ )
		state.stripes [ plane ].resize ( stripe_count * stripe_rows * stripe_w );

	int32_t luma_num = 0;

	for ( int32_t y = 0; y < ( h + 1 ) / 2; y += 16 ) {
		state.random = static_cast < uint32_t > ( grain.seed );
		state.random ^= static_cast < uint32_t > ( ( ( luma_num * 37 + 178 ) & 255 ) << 8 );
		state.random ^= static_cast < uint32_t > ( ( luma_num * 173 + 105 ) & 255 );

		for ( int32_t x = 0; x < ( w + 1 ) / 2; x += 16 ) {
			int32_t random = av1_grain_random ( state, 8 );
			int32_t offset_x = random >> 4;
			int32_t offset_y = random & 15;

			for ( int32_t plane = 0; plane < planes; plane++ ) {
				int32_t psx = plane ? sub_x : 0;
				int32_t psy = plane ? sub_y : 0;
				int32_t plane_offset_x = psx ? 6 + offset_x : 9 + offset_x * 2;
				int32_t plane_offset_y = psy ? 6 + offset_y : 9 + offset_y * 2;
				int32_t* stripe = state.stripes [ plane ].data ( ) + luma_num * stripe_rows * stripe_w;

				for ( int32_t i = 0; i < ( 34 >> psy ); i++ ) {
					for ( int32_t j = 0; j < ( 34 >> psx ); j++ ) {
						int32_t g = plane == 0 ? state.luma [ plane_offset_y + i ] [ plane_offset_x + j ] : plane == 1 ? state.cb [ plane_offset_y + i ] [ plane_offset_x + j ] : state.cr [ plane_offset_y + i ] [ plane_offset_x + j ];

						if ( psx == 0 ) {
							int32_t column = x * 2 + j;

							if ( j < 2 && grain.overlap && x > 0 ) {
								int32_t old = stripe [ i * stripe_w + column ];

								g = j == 0 ? old * 27 + g * 17 : old * 17 + g * 27;
								g = base::clamp ( ( g + 16 ) >> 5, state.low, state.high );
							}

							stripe [ i * stripe_w + column ] = g;
						} else {
							int32_t column = x + j;

							if ( j == 0 && grain.overlap && x > 0 ) {
								int32_t old = stripe [ i * stripe_w + column ];

								g = old * 23 + g * 22;
								g = base::clamp ( ( g + 16 ) >> 5, state.low, state.high );
							}

							stripe [ i * stripe_w + column ] = g;
						}
					}
				}
			}
		}

		luma_num++;
	}

	int32_t high = ( 256 << ( depth - 8 ) ) - 1;
	int32_t min_value = 0;
	int32_t max_luma = high;
	int32_t max_chroma = high;

	if ( grain.clip_restricted ) {
		min_value = 16 << ( depth - 8 );
		max_luma = 235 << ( depth - 8 );
		max_chroma = source.matrix == 0 ? max_luma : 240 << ( depth - 8 );
	}

	int32_t scaling_shift = grain.scaling_shift;
	const uint16_t* luma = source.planes [ 0 ].data ( );
	int32_t luma_stride = source.stride [ 0 ];

	for ( int32_t plane = 0; plane < planes; plane++ ) {
		int32_t psx = plane ? sub_x : 0;
		int32_t psy = plane ? sub_y : 0;
		int32_t plane_w = ( w + psx ) >> psx;
		int32_t plane_h = ( h + psy ) >> psy;
		const uint16_t* in = source.planes [ plane ].data ( );
		uint16_t* out = target.planes [ plane ].data ( );
		int32_t stride = source.stride [ plane ];
		bool active = plane == 0 ? grain.num_y > 0 : plane == 1 ? ( grain.num_cb > 0 || grain.chroma_from_luma ) : ( grain.num_cr > 0 || grain.chroma_from_luma );

		if ( !active )
			continue;

		int32_t mult = plane == 1 ? grain.cb_mult : grain.cr_mult;
		int32_t luma_mult = plane == 1 ? grain.cb_luma_mult : grain.cr_luma_mult;
		int32_t offset = plane == 1 ? grain.cb_offset : grain.cr_offset;

		for ( int32_t y = 0; y < plane_h; y++ ) {
			int32_t stripe_num = y >> ( 5 - psy );
			int32_t i = y - ( stripe_num << ( 5 - psy ) );
			const int32_t* stripe = state.stripes [ plane ].data ( ) + stripe_num * stripe_rows * stripe_w;
			const int32_t* previous = stripe_num > 0 ? stripe - stripe_rows * stripe_w : nullptr;

			for ( int32_t x = 0; x < plane_w; x++ ) {
				int32_t noise = stripe [ i * stripe_w + x ];

				if ( psy == 0 ) {
					if ( i < 2 && previous && grain.overlap ) {
						int32_t old = previous [ ( i + 32 ) * stripe_w + x ];

						noise = i == 0 ? old * 27 + noise * 17 : old * 17 + noise * 27;
						noise = base::clamp ( ( noise + 16 ) >> 5, state.low, state.high );
					}
				} else if ( i < 1 && previous && grain.overlap ) {
					int32_t old = previous [ ( i + 16 ) * stripe_w + x ];

					noise = old * 23 + noise * 22;
					noise = base::clamp ( ( noise + 16 ) >> 5, state.low, state.high );
				}

				int32_t original = in [ y * stride + x ];

				if ( plane == 0 ) {
					int32_t scaled = av1_grain_scale ( state.lut [ 0 ], original, depth ) * noise;

					noise = ( scaled + ( 1 << ( scaling_shift - 1 ) ) ) >> scaling_shift;
					out [ y * stride + x ] = static_cast < uint16_t > ( base::clamp ( original + noise, min_value, max_luma ) );

					continue;
				}

				int32_t luma_x = x << psx;
				int32_t luma_y = y << psy;
				int32_t luma_next = base::least ( luma_x + 1, w - 1 );
				int32_t average = psx ? ( luma [ luma_y * luma_stride + luma_x ] + luma [ luma_y * luma_stride + luma_next ] + 1 ) >> 1 : luma [ luma_y * luma_stride + luma_x ];
				int32_t merged = average;

				if ( !grain.chroma_from_luma ) {
					int32_t combined = average * ( luma_mult - 128 ) + original * ( mult - 128 );

					merged = base::clamp ( ( combined >> 6 ) + ( ( offset - 256 ) << ( depth - 8 ) ), 0, high );
				}

				int32_t scaled = av1_grain_scale ( state.lut [ plane ], merged, depth ) * noise;

				noise = ( scaled + ( 1 << ( scaling_shift - 1 ) ) ) >> scaling_shift;
				out [ y * stride + x ] = static_cast < uint16_t > ( base::clamp ( original + noise, min_value, max_chroma ) );
			}
		}
	}
}