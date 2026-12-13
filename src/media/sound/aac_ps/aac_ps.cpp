#include "media/sound/aac_ps/aac_ps.h"
#include "media/sound/aac_ps_tables/aac_ps_tables.h"
#include "media/sound/aac_sbr_tables/aac_sbr_tables.h"

void media::ps_hybrid_filter ( float ( *out ) [ 2 ], const float ( *in ) [ 2 ], const float* filter, int32_t stride, int32_t count ) {
	float re0 [ 6 ] = { };
	float re1 [ 6 ] = { };
	float im0 [ 6 ] = { };
	float im1 [ 6 ] = { };

	for ( int32_t j = 0; j < 6; j++ ) {
		re0 [ j ] = in [ j ] [ 0 ] + in [ 12 - j ] [ 0 ];
		re1 [ j ] = in [ j ] [ 1 ] - in [ 12 - j ] [ 1 ];
		im0 [ j ] = in [ j ] [ 1 ] + in [ 12 - j ] [ 1 ];
		im1 [ j ] = in [ j ] [ 0 ] - in [ 12 - j ] [ 0 ];
	}

	for ( int32_t i = 0; i < count; i++ ) {
		const float* row = filter + i * 16;
		float sum_re = row [ 12 ] * in [ 6 ] [ 0 ];
		float sum_im = row [ 12 ] * in [ 6 ] [ 1 ];

		for ( int32_t j = 0; j < 6; j++ ) {
			sum_re += row [ j * 2 ] * re0 [ j ] - row [ j * 2 + 1 ] * re1 [ j ];
			sum_im += row [ j * 2 ] * im0 [ j ] + row [ j * 2 + 1 ] * im1 [ j ];
		}

		out [ i * stride ] [ 0 ] = sum_re;
		out [ i * stride ] [ 1 ] = sum_im;
	}
}

void media::ps_hybrid_two ( const float ( *in ) [ 2 ], float ( *out ) [ ps_slots ] [ 2 ], bool reverse ) {
	const float filter [ 7 ] = { 0.0f, 0.01899487526049f, 0.0f, -0.07293139167538f, 0.0f, 0.30596630545168f, 0.5f };
	int32_t first = reverse ? 1 : 0;
	int32_t second = reverse ? 0 : 1;

	for ( int32_t i = 0; i < ps_slots; i++, in++ ) {
		float re_in = filter [ 6 ] * in [ 6 ] [ 0 ];
		float im_in = filter [ 6 ] * in [ 6 ] [ 1 ];
		float re_op = 0.0f;
		float im_op = 0.0f;

		for ( int32_t j = 0; j < 6; j += 2 ) {
			re_op += filter [ j + 1 ] * ( in [ j + 1 ] [ 0 ] + in [ 12 - j - 1 ] [ 0 ] );
			im_op += filter [ j + 1 ] * ( in [ j + 1 ] [ 1 ] + in [ 12 - j - 1 ] [ 1 ] );
		}

		out [ first ] [ i ] [ 0 ] = re_in + re_op;
		out [ first ] [ i ] [ 1 ] = im_in + im_op;
		out [ second ] [ i ] [ 0 ] = re_in - re_op;
		out [ second ] [ i ] [ 1 ] = im_in - im_op;
	}
}

void media::ps_hybrid_analysis ( ps_state& ps, float x [ 2 ] [ 38 ] [ 64 ] ) {
	float ( *out ) [ ps_slots ] [ 2 ] = ps.left;

	for ( int32_t i = 0; i < 5; i++ )
		for ( int32_t j = 0; j < 38; j++ ) {
			ps.input [ i ] [ j + 6 ] [ 0 ] = x [ 0 ] [ j ] [ i ];
			ps.input [ i ] [ j + 6 ] [ 1 ] = x [ 1 ] [ j ] [ i ];
		}

	int32_t first = 0;

	if ( ps.is34 ) {
		const float* filters [ 5 ] = { ps_f34_0_12, ps_f34_1_8, ps_f34_2_4, ps_f34_2_4, ps_f34_2_4 };
		const int32_t counts [ 5 ] = { 12, 8, 4, 4, 4 };
		const int32_t offsets [ 5 ] = { 0, 12, 20, 24, 28 };

		for ( int32_t q = 0; q < 5; q++ )
			for ( int32_t i = 0; i < ps_slots; i++ )
				ps_hybrid_filter ( out [ offsets [ q ] ] + i, ps.input [ q ] + i, filters [ q ], ps_slots, counts [ q ] );

		first = 27;

		for ( int32_t i = 5; i < 64; i++ )
			for ( int32_t j = 0; j < ps_slots; j++ ) {
				out [ first + i ] [ j ] [ 0 ] = x [ 0 ] [ j ] [ i ];
				out [ first + i ] [ j ] [ 1 ] = x [ 1 ] [ j ] [ i ];
			}
	}
	else {
		for ( int32_t i = 0; i < ps_slots; i++ ) {
			float temp [ 8 ] [ 2 ] = { };

			ps_hybrid_filter ( temp, ps.input [ 0 ] + i, ps_f20_0_8, 1, 8 );
			out [ 0 ] [ i ] [ 0 ] = temp [ 6 ] [ 0 ];
			out [ 0 ] [ i ] [ 1 ] = temp [ 6 ] [ 1 ];
			out [ 1 ] [ i ] [ 0 ] = temp [ 7 ] [ 0 ];
			out [ 1 ] [ i ] [ 1 ] = temp [ 7 ] [ 1 ];
			out [ 2 ] [ i ] [ 0 ] = temp [ 0 ] [ 0 ];
			out [ 2 ] [ i ] [ 1 ] = temp [ 0 ] [ 1 ];
			out [ 3 ] [ i ] [ 0 ] = temp [ 1 ] [ 0 ];
			out [ 3 ] [ i ] [ 1 ] = temp [ 1 ] [ 1 ];
			out [ 4 ] [ i ] [ 0 ] = temp [ 2 ] [ 0 ] + temp [ 5 ] [ 0 ];
			out [ 4 ] [ i ] [ 1 ] = temp [ 2 ] [ 1 ] + temp [ 5 ] [ 1 ];
			out [ 5 ] [ i ] [ 0 ] = temp [ 3 ] [ 0 ] + temp [ 4 ] [ 0 ];
			out [ 5 ] [ i ] [ 1 ] = temp [ 3 ] [ 1 ] + temp [ 4 ] [ 1 ];
		}

		ps_hybrid_two ( ps.input [ 1 ], out + 6, true );
		ps_hybrid_two ( ps.input [ 2 ], out + 8, false );
		first = 7;

		for ( int32_t i = 3; i < 64; i++ )
			for ( int32_t j = 0; j < ps_slots; j++ ) {
				out [ first + i ] [ j ] [ 0 ] = x [ 0 ] [ j ] [ i ];
				out [ first + i ] [ j ] [ 1 ] = x [ 1 ] [ j ] [ i ];
			}
	}

	for ( int32_t i = 0; i < 5; i++ )
		for ( int32_t j = 0; j < 6; j++ ) {
			ps.input [ i ] [ j ] [ 0 ] = ps.input [ i ] [ j + 32 ] [ 0 ];
			ps.input [ i ] [ j ] [ 1 ] = ps.input [ i ] [ j + 32 ] [ 1 ];
		}
}

void media::ps_hybrid_synthesis ( float x [ 2 ] [ 38 ] [ 64 ], float in [ ps_max_bands ] [ ps_slots ] [ 2 ], bool is34 ) {
	int32_t first = 0;
	int32_t from = 0;

	if ( is34 ) {
		for ( int32_t n = 0; n < ps_slots; n++ ) {
			for ( int32_t i = 0; i < 5; i++ ) {
				x [ 0 ] [ n ] [ i ] = 0.0f;
				x [ 1 ] [ n ] [ i ] = 0.0f;
			}

			for ( int32_t i = 0; i < 12; i++ ) {
				x [ 0 ] [ n ] [ 0 ] += in [ i ] [ n ] [ 0 ];
				x [ 1 ] [ n ] [ 0 ] += in [ i ] [ n ] [ 1 ];
			}

			for ( int32_t i = 0; i < 8; i++ ) {
				x [ 0 ] [ n ] [ 1 ] += in [ 12 + i ] [ n ] [ 0 ];
				x [ 1 ] [ n ] [ 1 ] += in [ 12 + i ] [ n ] [ 1 ];
			}

			for ( int32_t i = 0; i < 4; i++ ) {
				x [ 0 ] [ n ] [ 2 ] += in [ 20 + i ] [ n ] [ 0 ];
				x [ 1 ] [ n ] [ 2 ] += in [ 20 + i ] [ n ] [ 1 ];
				x [ 0 ] [ n ] [ 3 ] += in [ 24 + i ] [ n ] [ 0 ];
				x [ 1 ] [ n ] [ 3 ] += in [ 24 + i ] [ n ] [ 1 ];
				x [ 0 ] [ n ] [ 4 ] += in [ 28 + i ] [ n ] [ 0 ];
				x [ 1 ] [ n ] [ 4 ] += in [ 28 + i ] [ n ] [ 1 ];
			}
		}

		first = 27;
		from = 5;
	}
	else {
		for ( int32_t n = 0; n < ps_slots; n++ ) {
			x [ 0 ] [ n ] [ 0 ] = in [ 0 ] [ n ] [ 0 ] + in [ 1 ] [ n ] [ 0 ] + in [ 2 ] [ n ] [ 0 ] + in [ 3 ] [ n ] [ 0 ] + in [ 4 ] [ n ] [ 0 ] + in [ 5 ] [ n ] [ 0 ];
			x [ 1 ] [ n ] [ 0 ] = in [ 0 ] [ n ] [ 1 ] + in [ 1 ] [ n ] [ 1 ] + in [ 2 ] [ n ] [ 1 ] + in [ 3 ] [ n ] [ 1 ] + in [ 4 ] [ n ] [ 1 ] + in [ 5 ] [ n ] [ 1 ];
			x [ 0 ] [ n ] [ 1 ] = in [ 6 ] [ n ] [ 0 ] + in [ 7 ] [ n ] [ 0 ];
			x [ 1 ] [ n ] [ 1 ] = in [ 6 ] [ n ] [ 1 ] + in [ 7 ] [ n ] [ 1 ];
			x [ 0 ] [ n ] [ 2 ] = in [ 8 ] [ n ] [ 0 ] + in [ 9 ] [ n ] [ 0 ];
			x [ 1 ] [ n ] [ 2 ] = in [ 8 ] [ n ] [ 1 ] + in [ 9 ] [ n ] [ 1 ];
		}

		first = 7;
		from = 3;
	}

	for ( int32_t i = from; i < 64; i++ )
		for ( int32_t n = 0; n < ps_slots; n++ ) {
			x [ 0 ] [ n ] [ i ] = in [ first + i ] [ n ] [ 0 ];
			x [ 1 ] [ n ] [ i ] = in [ first + i ] [ n ] [ 1 ];
		}
}

void media::ps_decorrelation ( ps_state& ps ) {
	const int32_t par_bands [ 2 ] = { 20, 34 };
	const int32_t bands [ 2 ] = { 71, 91 };
	const int32_t decay_cutoff [ 2 ] = { 10, 32 };
	const int32_t allpass_bands [ 2 ] = { 30, 50 };
	const int32_t short_band [ 2 ] = { 42, 62 };
	const float coefficients [ 3 ] = { 0.65143905753106f, 0.56471812200776f, 0.48954165955695f };
	int32_t is34 = ps.is34 ? 1 : 0;
	const int8_t* k_to_i = ps.is34 ? ps_k_to_i_34 : ps_k_to_i_20;
	float power [ ps_max_parameters ] [ ps_slots ] = { };
	float gain [ ps_max_parameters ] [ ps_slots ] = { };
	const float ( *s ) [ ps_slots ] [ 2 ] = ps.left;
	float ( *out ) [ ps_slots ] [ 2 ] = ps.right;

	if ( ps.is34 != ps.is34_old ) {
		for ( int32_t i = 0; i < ps_max_parameters; i++ ) {
			ps.peak_decay [ i ] = 0.0f;
			ps.power_smooth [ i ] = 0.0f;
			ps.peak_smooth [ i ] = 0.0f;
		}

		for ( int32_t k = 0; k < ps_max_bands; k++ )
			for ( int32_t n = 0; n < ps_slots + ps_max_delay; n++ ) {
				ps.delay [ k ] [ n ] [ 0 ] = 0.0f;
				ps.delay [ k ] [ n ] [ 1 ] = 0.0f;
			}

		for ( int32_t k = 0; k < ps_allpass_bands; k++ )
			for ( int32_t m = 0; m < ps_links; m++ )
				for ( int32_t n = 0; n < ps_slots + ps_link_delay; n++ ) {
					ps.allpass [ k ] [ m ] [ n ] [ 0 ] = 0.0f;
					ps.allpass [ k ] [ m ] [ n ] [ 1 ] = 0.0f;
				}
	}

	for ( int32_t k = 0; k < bands [ is34 ]; k++ ) {
		int32_t i = k_to_i [ k ];

		for ( int32_t n = 0; n < ps_slots; n++ )
			power [ i ] [ n ] += s [ k ] [ n ] [ 0 ] * s [ k ] [ n ] [ 0 ] + s [ k ] [ n ] [ 1 ] * s [ k ] [ n ] [ 1 ];
	}

	for ( int32_t i = 0; i < par_bands [ is34 ]; i++ )
		for ( int32_t n = 0; n < ps_slots; n++ ) {
			float decayed = 0.76592833836465f * ps.peak_decay [ i ];

			ps.peak_decay [ i ] = decayed > power [ i ] [ n ] ? decayed : power [ i ] [ n ];
			ps.power_smooth [ i ] += 0.25f * ( power [ i ] [ n ] - ps.power_smooth [ i ] );
			ps.peak_smooth [ i ] += 0.25f * ( ps.peak_decay [ i ] - power [ i ] [ n ] - ps.peak_smooth [ i ] );

			float denominator = 1.5f * ps.peak_smooth [ i ];

			gain [ i ] [ n ] = denominator > ps.power_smooth [ i ] ? ps.power_smooth [ i ] / denominator : 1.0f;
		}

	int32_t k = 0;

	for ( ; k < allpass_bands [ is34 ]; k++ ) {
		int32_t b = k_to_i [ k ];
		float slope = 1.0f - 0.05f * static_cast < float > ( k - decay_cutoff [ is34 ] );

		slope = slope < 0.0f ? 0.0f : slope > 1.0f ? 1.0f : slope;

		for ( int32_t n = 0; n < ps_max_delay; n++ ) {
			ps.delay [ k ] [ n ] [ 0 ] = ps.delay [ k ] [ n + ps_slots ] [ 0 ];
			ps.delay [ k ] [ n ] [ 1 ] = ps.delay [ k ] [ n + ps_slots ] [ 1 ];
		}

		for ( int32_t n = 0; n < ps_slots; n++ ) {
			ps.delay [ k ] [ ps_max_delay + n ] [ 0 ] = s [ k ] [ n ] [ 0 ];
			ps.delay [ k ] [ ps_max_delay + n ] [ 1 ] = s [ k ] [ n ] [ 1 ];
		}

		for ( int32_t m = 0; m < ps_links; m++ )
			for ( int32_t n = 0; n < ps_link_delay; n++ ) {
				ps.allpass [ k ] [ m ] [ n ] [ 0 ] = ps.allpass [ k ] [ m ] [ n + ps_slots ] [ 0 ];
				ps.allpass [ k ] [ m ] [ n ] [ 1 ] = ps.allpass [ k ] [ m ] [ n + ps_slots ] [ 1 ];
			}

		const float ( *delay ) [ 2 ] = ps.delay [ k ] + ps_max_delay - 2;
		const float* phi = ps_phi_fract + is34 * 100 + k * 2;
		const float* fraction = ps_q_fract + is34 * 300 + k * 6;
		float ag [ ps_links ] = { };

		for ( int32_t m = 0; m < ps_links; m++ )
			ag [ m ] = coefficients [ m ] * slope;

		for ( int32_t n = 0; n < ps_slots; n++ ) {
			float in_re = delay [ n ] [ 0 ] * phi [ 0 ] - delay [ n ] [ 1 ] * phi [ 1 ];
			float in_im = delay [ n ] [ 0 ] * phi [ 1 ] + delay [ n ] [ 1 ] * phi [ 0 ];

			for ( int32_t m = 0; m < ps_links; m++ ) {
				float a_re = ag [ m ] * in_re;
				float a_im = ag [ m ] * in_im;
				float link_re = ps.allpass [ k ] [ m ] [ n + 2 - m ] [ 0 ];
				float link_im = ps.allpass [ k ] [ m ] [ n + 2 - m ] [ 1 ];
				float fraction_re = fraction [ m * 2 ];
				float fraction_im = fraction [ m * 2 + 1 ];
				float kept_re = in_re;
				float kept_im = in_im;

				in_re = link_re * fraction_re - link_im * fraction_im;
				in_re -= a_re;
				in_im = link_re * fraction_im + link_im * fraction_re;
				in_im -= a_im;
				ps.allpass [ k ] [ m ] [ n + 5 ] [ 0 ] = kept_re + ag [ m ] * in_re;
				ps.allpass [ k ] [ m ] [ n + 5 ] [ 1 ] = kept_im + ag [ m ] * in_im;
			}

			out [ k ] [ n ] [ 0 ] = gain [ b ] [ n ] * in_re;
			out [ k ] [ n ] [ 1 ] = gain [ b ] [ n ] * in_im;
		}
	}

	for ( ; k < bands [ is34 ]; k++ ) {
		int32_t i = k_to_i [ k ];
		int32_t lag = k < short_band [ is34 ] ? 14 : 1;

		for ( int32_t n = 0; n < ps_max_delay; n++ ) {
			ps.delay [ k ] [ n ] [ 0 ] = ps.delay [ k ] [ n + ps_slots ] [ 0 ];
			ps.delay [ k ] [ n ] [ 1 ] = ps.delay [ k ] [ n + ps_slots ] [ 1 ];
		}

		for ( int32_t n = 0; n < ps_slots; n++ ) {
			ps.delay [ k ] [ ps_max_delay + n ] [ 0 ] = s [ k ] [ n ] [ 0 ];
			ps.delay [ k ] [ ps_max_delay + n ] [ 1 ] = s [ k ] [ n ] [ 1 ];
		}

		const float ( *delay ) [ 2 ] = ps.delay [ k ] + ps_max_delay - lag;

		for ( int32_t n = 0; n < ps_slots; n++ ) {
			out [ k ] [ n ] [ 0 ] = delay [ n ] [ 0 ] * gain [ i ] [ n ];
			out [ k ] [ n ] [ 1 ] = delay [ n ] [ 1 ] * gain [ i ] [ n ];
		}
	}
}

void media::ps_map_index ( int8_t* mapped, const int8_t* values, int32_t count, bool to34, bool full ) {
	if ( to34 ) {
		if ( count == 20 || count == 11 ) {
			if ( full ) {
				const int8_t source [ 17 ] = { 19, 19, 18, 18, 18, 18, 17, 17, 16, 16, 15, 15, 14, 14, 13, 12, 11 };

				for ( int32_t i = 0; i < 17; i++ )
					mapped [ 33 - i ] = values [ source [ i ] ];
			}

			mapped [ 16 ] = values [ 10 ];
			mapped [ 15 ] = values [ 9 ];
			mapped [ 14 ] = values [ 9 ];
			mapped [ 13 ] = values [ 8 ];
			mapped [ 12 ] = values [ 8 ];
			mapped [ 11 ] = values [ 7 ];
			mapped [ 10 ] = values [ 6 ];
			mapped [ 9 ] = values [ 5 ];
			mapped [ 8 ] = values [ 5 ];
			mapped [ 7 ] = values [ 4 ];
			mapped [ 6 ] = values [ 4 ];
			mapped [ 5 ] = values [ 3 ];
			mapped [ 4 ] = static_cast < int8_t > ( ( values [ 2 ] + values [ 3 ] ) / 2 );
			mapped [ 3 ] = values [ 2 ];
			mapped [ 2 ] = values [ 1 ];
			mapped [ 1 ] = static_cast < int8_t > ( ( values [ 0 ] + values [ 1 ] ) / 2 );
			mapped [ 0 ] = values [ 0 ];
		}
		else if ( count == 10 || count == 5 ) {
			if ( full ) {
				const int8_t source [ 18 ] = { 9, 9, 9, 9, 9, 9, 8, 8, 8, 8, 7, 7, 7, 7, 6, 6, 5, 5 };

				for ( int32_t i = 0; i < 18; i++ )
					mapped [ 33 - i ] = values [ source [ i ] ];
			}
			else
				mapped [ 16 ] = 0;

			const int8_t low [ 16 ] = { 0, 0, 0, 1, 1, 1, 2, 2, 2, 2, 3, 3, 4, 4, 4, 4 };

			for ( int32_t i = 0; i < 16; i++ )
				mapped [ i ] = values [ low [ i ] ];
		}
		else
			for ( int32_t i = 0; i < ps_max_parameters; i++ )
				mapped [ i ] = values [ i ];

		return;
	}

	if ( count == 34 || count == 17 ) {
		mapped [ 0 ] = static_cast < int8_t > ( ( 2 * values [ 0 ] + values [ 1 ] ) / 3 );
		mapped [ 1 ] = static_cast < int8_t > ( ( values [ 1 ] + 2 * values [ 2 ] ) / 3 );
		mapped [ 2 ] = static_cast < int8_t > ( ( 2 * values [ 3 ] + values [ 4 ] ) / 3 );
		mapped [ 3 ] = static_cast < int8_t > ( ( values [ 4 ] + 2 * values [ 5 ] ) / 3 );
		mapped [ 4 ] = static_cast < int8_t > ( ( values [ 6 ] + values [ 7 ] ) / 2 );
		mapped [ 5 ] = static_cast < int8_t > ( ( values [ 8 ] + values [ 9 ] ) / 2 );
		mapped [ 6 ] = values [ 10 ];
		mapped [ 7 ] = values [ 11 ];
		mapped [ 8 ] = static_cast < int8_t > ( ( values [ 12 ] + values [ 13 ] ) / 2 );
		mapped [ 9 ] = static_cast < int8_t > ( ( values [ 14 ] + values [ 15 ] ) / 2 );
		mapped [ 10 ] = values [ 16 ];

		if ( full ) {
			mapped [ 11 ] = values [ 17 ];
			mapped [ 12 ] = values [ 18 ];
			mapped [ 13 ] = values [ 19 ];
			mapped [ 14 ] = static_cast < int8_t > ( ( values [ 20 ] + values [ 21 ] ) / 2 );
			mapped [ 15 ] = static_cast < int8_t > ( ( values [ 22 ] + values [ 23 ] ) / 2 );
			mapped [ 16 ] = static_cast < int8_t > ( ( values [ 24 ] + values [ 25 ] ) / 2 );
			mapped [ 17 ] = static_cast < int8_t > ( ( values [ 26 ] + values [ 27 ] ) / 2 );
			mapped [ 18 ] = static_cast < int8_t > ( ( values [ 28 ] + values [ 29 ] + values [ 30 ] + values [ 31 ] ) / 4 );
			mapped [ 19 ] = static_cast < int8_t > ( ( values [ 32 ] + values [ 33 ] ) / 2 );
		}
	}
	else if ( count == 10 || count == 5 ) {
		int32_t b = full ? 9 : 4;

		if ( !full )
			mapped [ 10 ] = 0;

		for ( ; b >= 0; b-- ) {
			mapped [ 2 * b + 1 ] = values [ b ];
			mapped [ 2 * b ] = values [ b ];
		}
	}
	else
		for ( int32_t i = 0; i < ps_max_parameters; i++ )
			mapped [ i ] = values [ i ];
}

void media::ps_map_values ( float* values, bool to34 ) {
	if ( to34 ) {
		const int8_t source [ 28 ] = { 19, 19, 18, 18, 18, 18, 17, 17, 16, 16, 15, 15, 14, 14, 13, 12, 11, 10, 9, 9, 8, 8, 7, 6, 5, 5, 4, 4 };

		for ( int32_t i = 0; i < 28; i++ )
			values [ 33 - i ] = values [ source [ i ] ];

		values [ 5 ] = values [ 3 ];
		values [ 4 ] = ( values [ 2 ] + values [ 3 ] ) * 0.5f;
		values [ 3 ] = values [ 2 ];
		values [ 2 ] = values [ 1 ];
		values [ 1 ] = ( values [ 0 ] + values [ 1 ] ) * 0.5f;

		return;
	}

	values [ 0 ] = ( 2 * values [ 0 ] + values [ 1 ] ) * 0.33333333f;
	values [ 1 ] = ( values [ 1 ] + 2 * values [ 2 ] ) * 0.33333333f;
	values [ 2 ] = ( 2 * values [ 3 ] + values [ 4 ] ) * 0.33333333f;
	values [ 3 ] = ( values [ 4 ] + 2 * values [ 5 ] ) * 0.33333333f;
	values [ 4 ] = ( values [ 6 ] + values [ 7 ] ) * 0.5f;
	values [ 5 ] = ( values [ 8 ] + values [ 9 ] ) * 0.5f;
	values [ 6 ] = values [ 10 ];
	values [ 7 ] = values [ 11 ];
	values [ 8 ] = ( values [ 12 ] + values [ 13 ] ) * 0.5f;
	values [ 9 ] = ( values [ 14 ] + values [ 15 ] ) * 0.5f;
	values [ 10 ] = values [ 16 ];
	values [ 11 ] = values [ 17 ];
	values [ 12 ] = values [ 18 ];
	values [ 13 ] = values [ 19 ];
	values [ 14 ] = ( values [ 20 ] + values [ 21 ] ) * 0.5f;
	values [ 15 ] = ( values [ 22 ] + values [ 23 ] ) * 0.5f;
	values [ 16 ] = ( values [ 24 ] + values [ 25 ] ) * 0.5f;
	values [ 17 ] = ( values [ 26 ] + values [ 27 ] ) * 0.5f;
	values [ 18 ] = ( values [ 28 ] + values [ 29 ] + values [ 30 ] + values [ 31 ] ) * 0.25f;
	values [ 19 ] = ( values [ 32 ] + values [ 33 ] ) * 0.5f;
}

void media::ps_stereo ( ps_state& ps ) {
	const int32_t par_bands [ 2 ] = { 20, 34 };
	const int32_t phase_bands [ 2 ] = { 11, 17 };
	const int32_t bands [ 2 ] = { 71, 91 };
	int32_t is34 = ps.is34 ? 1 : 0;
	const int8_t* k_to_i = ps.is34 ? ps_k_to_i_34 : ps_k_to_i_20;
	const float* table = ps.icc_mode < 3 ? ps_ha : ps_hb;
	float ( *h [ 4 ] ) [ ps_max_envelopes + 1 ] [ ps_max_parameters ] = { ps.h11, ps.h12, ps.h21, ps.h22 };
	int8_t iid [ ps_max_envelopes ] [ ps_max_parameters ] = { };
	int8_t icc [ ps_max_envelopes ] [ ps_max_parameters ] = { };
	int8_t ipd [ ps_max_envelopes ] [ ps_max_parameters ] = { };
	int8_t opd [ ps_max_envelopes ] [ ps_max_parameters ] = { };

	if ( ps.num_env_old )
		for ( int32_t q = 0; q < 4; q++ )
			for ( int32_t p = 0; p < 2; p++ )
				for ( int32_t b = 0; b < ps_max_parameters; b++ )
					h [ q ] [ p ] [ 0 ] [ b ] = h [ q ] [ p ] [ ps.num_env_old ] [ b ];

	for ( int32_t e = 0; e < ps.num_env; e++ ) {
		ps_map_index ( iid [ e ], ps.iid [ e ], ps.nr_iid, ps.is34, true );
		ps_map_index ( icc [ e ], ps.icc [ e ], ps.nr_icc, ps.is34, true );

		if ( ps.enable_phase ) {
			ps_map_index ( ipd [ e ], ps.ipd [ e ], ps.nr_phase, ps.is34, false );
			ps_map_index ( opd [ e ], ps.opd [ e ], ps.nr_phase, ps.is34, false );
		}
	}

	if ( ps.is34 != ps.is34_old ) {
		for ( int32_t q = 0; q < 4; q++ )
			for ( int32_t p = 0; p < 2; p++ )
				ps_map_values ( h [ q ] [ p ] [ 0 ], ps.is34 );

		for ( int32_t i = 0; i < ps_max_phase; i++ ) {
			ps.opd_history [ i ] = 0;
			ps.ipd_history [ i ] = 0;
		}
	}

	for ( int32_t e = 0; e < ps.num_env; e++ ) {
		for ( int32_t b = 0; b < par_bands [ is34 ]; b++ ) {
			const float* entry = table + ( ( iid [ e ] [ b ] + 7 + 23 * ps.iid_quant ) * 8 + icc [ e ] [ b ] ) * 4;
			float h11 = entry [ 0 ];
			float h12 = entry [ 1 ];
			float h21 = entry [ 2 ];
			float h22 = entry [ 3 ];

			if ( ps.enable_phase && b < phase_bands [ is34 ] ) {
				int32_t opd_index = ps.opd_history [ b ] * 8 + opd [ e ] [ b ];
				int32_t ipd_index = ps.ipd_history [ b ] * 8 + ipd [ e ] [ b ];
				float opd_re = ps_pd_re [ opd_index ];
				float opd_im = ps_pd_im [ opd_index ];
				float ipd_re = ps_pd_re [ ipd_index ];
				float ipd_im = ps_pd_im [ ipd_index ];

				ps.opd_history [ b ] = static_cast < int8_t > ( opd_index & 0x3F );
				ps.ipd_history [ b ] = static_cast < int8_t > ( ipd_index & 0x3F );

				float adjust_re = opd_re * ipd_re + opd_im * ipd_im;
				float adjust_im = opd_im * ipd_re - opd_re * ipd_im;
				float h11i = h11 * opd_im;

				h11 = h11 * opd_re;

				float h12i = h12 * adjust_im;

				h12 = h12 * adjust_re;

				float h21i = h21 * opd_im;

				h21 = h21 * opd_re;

				float h22i = h22 * adjust_im;

				h22 = h22 * adjust_re;
				ps.h11 [ 1 ] [ e + 1 ] [ b ] = h11i;
				ps.h12 [ 1 ] [ e + 1 ] [ b ] = h12i;
				ps.h21 [ 1 ] [ e + 1 ] [ b ] = h21i;
				ps.h22 [ 1 ] [ e + 1 ] [ b ] = h22i;
			}

			ps.h11 [ 0 ] [ e + 1 ] [ b ] = h11;
			ps.h12 [ 0 ] [ e + 1 ] [ b ] = h12;
			ps.h21 [ 0 ] [ e + 1 ] [ b ] = h21;
			ps.h22 [ 0 ] [ e + 1 ] [ b ] = h22;
		}

		for ( int32_t k = 0; k < bands [ is34 ]; k++ ) {
			int32_t start = ps.border [ e ];
			int32_t stop = ps.border [ e + 1 ];
			float width = 1.0f / static_cast < float > ( stop - start ? stop - start : 1 );
			int32_t b = k_to_i [ k ];
			float value [ 2 ] [ 4 ] = { };
			float step [ 2 ] [ 4 ] = { };

			for ( int32_t q = 0; q < 4; q++ )
				value [ 0 ] [ q ] = h [ q ] [ 0 ] [ e ] [ b ];

			if ( ps.enable_phase ) {
				bool flip = ( ps.is34 && k <= 13 && k >= 9 ) || ( !ps.is34 && k <= 1 );

				for ( int32_t q = 0; q < 4; q++ )
					value [ 1 ] [ q ] = flip ? -h [ q ] [ 1 ] [ e ] [ b ] : h [ q ] [ 1 ] [ e ] [ b ];
			}

			for ( int32_t q = 0; q < 4; q++ )
				step [ 0 ] [ q ] = ( h [ q ] [ 0 ] [ e + 1 ] [ b ] - value [ 0 ] [ q ] ) * width;

			if ( ps.enable_phase )
				for ( int32_t q = 0; q < 4; q++ )
					step [ 1 ] [ q ] = ( h [ q ] [ 1 ] [ e + 1 ] [ b ] - value [ 1 ] [ q ] ) * width;

			if ( stop - start == 0 )
				continue;

			float ( *l ) [ 2 ] = ps.left [ k ] + 1 + start;
			float ( *r ) [ 2 ] = ps.right [ k ] + 1 + start;
			float h00 = value [ 0 ] [ 0 ];
			float h01 = value [ 0 ] [ 1 ];
			float h02 = value [ 0 ] [ 2 ];
			float h03 = value [ 0 ] [ 3 ];
			float h10 = value [ 1 ] [ 0 ];
			float h11 = value [ 1 ] [ 1 ];
			float h12 = value [ 1 ] [ 2 ];
			float h13 = value [ 1 ] [ 3 ];

			for ( int32_t n = 0; n < stop - start; n++ ) {
				float l_re = l [ n ] [ 0 ];
				float l_im = l [ n ] [ 1 ];
				float r_re = r [ n ] [ 0 ];
				float r_im = r [ n ] [ 1 ];

				h00 += step [ 0 ] [ 0 ];
				h01 += step [ 0 ] [ 1 ];
				h02 += step [ 0 ] [ 2 ];
				h03 += step [ 0 ] [ 3 ];

				if ( ps.enable_phase ) {
					h10 += step [ 1 ] [ 0 ];
					h11 += step [ 1 ] [ 1 ];
					h12 += step [ 1 ] [ 2 ];
					h13 += step [ 1 ] [ 3 ];
					l [ n ] [ 0 ] = h00 * l_re + h02 * r_re - h10 * l_im - h12 * r_im;
					l [ n ] [ 1 ] = h00 * l_im + h02 * r_im + h10 * l_re + h12 * r_re;
					r [ n ] [ 0 ] = h01 * l_re + h03 * r_re - h11 * l_im - h13 * r_im;
					r [ n ] [ 1 ] = h01 * l_im + h03 * r_im + h11 * l_re + h13 * r_re;
				}
				else {
					l [ n ] [ 0 ] = h00 * l_re + h02 * r_re;
					l [ n ] [ 1 ] = h00 * l_im + h02 * r_im;
					r [ n ] [ 0 ] = h01 * l_re + h03 * r_re;
					r [ n ] [ 1 ] = h01 * l_im + h03 * r_im;
				}
			}
		}
	}
}

void media::ps_apply ( ps_state& ps, float left [ 2 ] [ 38 ] [ 64 ], float right [ 2 ] [ 38 ] [ 64 ], int32_t top ) {
	const int32_t bands [ 2 ] = { 71, 91 };
	const int32_t allpass_bands [ 2 ] = { 30, 50 };
	int32_t is34 = ps.is34 ? 1 : 0;

	top += bands [ is34 ] - 64;

	for ( int32_t k = top; k < bands [ is34 ]; k++ )
		for ( int32_t n = 0; n < ps_slots + ps_max_delay; n++ ) {
			ps.delay [ k ] [ n ] [ 0 ] = 0.0f;
			ps.delay [ k ] [ n ] [ 1 ] = 0.0f;
		}

	for ( int32_t k = top; k < allpass_bands [ is34 ]; k++ )
		for ( int32_t m = 0; m < ps_links; m++ )
			for ( int32_t n = 0; n < ps_slots + ps_link_delay; n++ ) {
				ps.allpass [ k ] [ m ] [ n ] [ 0 ] = 0.0f;
				ps.allpass [ k ] [ m ] [ n ] [ 1 ] = 0.0f;
			}

	ps_hybrid_analysis ( ps, left );
	ps_decorrelation ( ps );
	ps_stereo ( ps );
	ps_hybrid_synthesis ( left, ps.left, ps.is34 );
	ps_hybrid_synthesis ( right, ps.right, ps.is34 );
}