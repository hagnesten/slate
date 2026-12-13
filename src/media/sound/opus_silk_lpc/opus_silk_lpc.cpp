#include "media/sound/opus_silk_lpc/opus_silk_lpc.h"
#include "media/sound/opus_silk_tables/opus_silk_tables.h"
#include "media/sound/opus_silk_math/opus_silk_math.h"

void media::silk_codebook_pick ( silk_codebook& out, bool wide ) {
	out.vectors = 32;

	if ( wide ) {
		out.order = 16;
		out.step_q16 = 9830;
		out.first_q8 = silk_nlsf_cb1_wb_q8;
		out.weights_q9 = silk_nlsf_cb1_wb_wght_q9;
		out.first_icdf = silk_nlsf_cb1_icdf_wb;
		out.prediction_q8 = silk_nlsf_pred_wb_q8;
		out.select = silk_nlsf_cb2_select_wb;
		out.second_icdf = silk_nlsf_cb2_icdf_wb;
		out.minimum_q15 = silk_nlsf_delta_min_wb_q15;
	}
	else {
		out.order = 10;
		out.step_q16 = 11796;
		out.first_q8 = silk_nlsf_cb1_nb_mb_q8;
		out.weights_q9 = silk_nlsf_cb1_wght_q9;
		out.first_icdf = silk_nlsf_cb1_icdf_nb_mb;
		out.prediction_q8 = silk_nlsf_pred_nb_mb_q8;
		out.select = silk_nlsf_cb2_select_nb_mb;
		out.second_icdf = silk_nlsf_cb2_icdf_nb_mb;
		out.minimum_q15 = silk_nlsf_delta_min_nb_mb_q15;
	}
}

void media::silk_nlsf_unpack ( int16_t* entropy_index, uint8_t* prediction_q8, const silk_codebook& book, int32_t first ) {
	const uint8_t* select = book.select + first * book.order / 2;

	for ( int32_t i = 0; i < book.order; i += 2 ) {
		uint8_t entry = *select++;

		entropy_index [ i ] = static_cast < int16_t > ( ( ( entry >> 1 ) & 7 ) * 9 );
		prediction_q8 [ i ] = book.prediction_q8 [ i + ( entry & 1 ) * ( book.order - 1 ) ];
		entropy_index [ i + 1 ] = static_cast < int16_t > ( ( ( entry >> 5 ) & 7 ) * 9 );
		prediction_q8 [ i + 1 ] = book.prediction_q8 [ i + ( ( entry >> 4 ) & 1 ) * ( book.order - 1 ) + 1 ];
	}
}

void media::silk_nlsf_stabilize ( int16_t* nlsf_q15, const int16_t* minimum_q15, int32_t order ) {
	int32_t loops = 0;

	for ( ; loops < 20; loops++ ) {
		int32_t smallest = nlsf_q15 [ 0 ] - minimum_q15 [ 0 ];
		int32_t at = 0;

		for ( int32_t i = 1; i <= order - 1; i++ ) {
			int32_t difference = nlsf_q15 [ i ] - ( nlsf_q15 [ i - 1 ] + minimum_q15 [ i ] );

			if ( difference < smallest ) {
				smallest = difference;
				at = i;
			}
		}

		int32_t last = ( 1 << 15 ) - ( nlsf_q15 [ order - 1 ] + minimum_q15 [ order ] );

		if ( last < smallest ) {
			smallest = last;
			at = order;
		}

		if ( smallest >= 0 )
			return;

		if ( at == 0 )
			nlsf_q15 [ 0 ] = minimum_q15 [ 0 ];
		else if ( at == order )
			nlsf_q15 [ order - 1 ] = static_cast < int16_t > ( ( 1 << 15 ) - minimum_q15 [ order ] );
		else {
			int32_t lowest = 0;

			for ( int32_t k = 0; k < at; k++ )
				lowest += minimum_q15 [ k ];

			lowest += minimum_q15 [ at ] >> 1;

			int32_t highest = 1 << 15;

			for ( int32_t k = order; k > at; k-- )
				highest -= minimum_q15 [ k ];

			highest -= minimum_q15 [ at ] >> 1;

			int16_t center = static_cast < int16_t > ( silk_limit ( silk_round_shift ( static_cast < int32_t > ( nlsf_q15 [ at - 1 ] ) + nlsf_q15 [ at ], 1 ), lowest, highest ) );

			nlsf_q15 [ at - 1 ] = static_cast < int16_t > ( center - ( minimum_q15 [ at ] >> 1 ) );
			nlsf_q15 [ at ] = static_cast < int16_t > ( nlsf_q15 [ at - 1 ] + minimum_q15 [ at ] );
		}
	}

	for ( int32_t i = 1; i < order; i++ ) {
		int16_t value = nlsf_q15 [ i ];
		int32_t j = i - 1;

		while ( j >= 0 && value < nlsf_q15 [ j ] ) {
			nlsf_q15 [ j + 1 ] = nlsf_q15 [ j ];
			j--;
		}

		nlsf_q15 [ j + 1 ] = value;
	}

	nlsf_q15 [ 0 ] = static_cast < int16_t > ( nlsf_q15 [ 0 ] > minimum_q15 [ 0 ] ? nlsf_q15 [ 0 ] : minimum_q15 [ 0 ] );

	for ( int32_t i = 1; i < order; i++ ) {
		int32_t floor = silk_limit ( static_cast < int32_t > ( nlsf_q15 [ i - 1 ] ) + minimum_q15 [ i ], -32768, 32767 );

		nlsf_q15 [ i ] = static_cast < int16_t > ( nlsf_q15 [ i ] > floor ? nlsf_q15 [ i ] : floor );
	}

	int32_t ceiling = ( 1 << 15 ) - minimum_q15 [ order ];

	nlsf_q15 [ order - 1 ] = static_cast < int16_t > ( nlsf_q15 [ order - 1 ] < ceiling ? nlsf_q15 [ order - 1 ] : ceiling );

	for ( int32_t i = order - 2; i >= 0; i-- ) {
		int32_t top = nlsf_q15 [ i + 1 ] - minimum_q15 [ i + 1 ];

		nlsf_q15 [ i ] = static_cast < int16_t > ( nlsf_q15 [ i ] < top ? nlsf_q15 [ i ] : top );
	}
}

void media::silk_nlsf_decode ( int16_t* nlsf_q15, const int8_t* indices, const silk_codebook& book ) {
	int16_t entropy_index [ 16 ] = { };
	uint8_t prediction_q8 [ 16 ] = { };
	int16_t residual_q10 [ 16 ] = { };

	silk_nlsf_unpack ( entropy_index, prediction_q8, book, indices [ 0 ] );

	int32_t out_q10 = 0;

	for ( int32_t i = book.order - 1; i >= 0; i-- ) {
		int32_t predicted = silk_mul_bb ( out_q10, static_cast < int16_t > ( prediction_q8 [ i ] ) ) >> 8;

		out_q10 = indices [ i + 1 ] * 1024;

		if ( out_q10 > 0 )
			out_q10 = static_cast < int16_t > ( out_q10 - 102 );
		else if ( out_q10 < 0 )
			out_q10 = static_cast < int16_t > ( out_q10 + 102 );

		out_q10 = silk_mla_wb ( predicted, out_q10, book.step_q16 );
		residual_q10 [ i ] = static_cast < int16_t > ( out_q10 );
	}

	const uint8_t* element = book.first_q8 + indices [ 0 ] * book.order;
	const int16_t* weight = book.weights_q9 + indices [ 0 ] * book.order;

	for ( int32_t i = 0; i < book.order; i++ ) {
		int32_t value = silk_shift_left ( static_cast < int32_t > ( residual_q10 [ i ] ), 14 ) / weight [ i ] + silk_shift_left ( static_cast < int16_t > ( element [ i ] ), 7 );

		nlsf_q15 [ i ] = static_cast < int16_t > ( silk_limit ( value, 0, 32767 ) );
	}

	silk_nlsf_stabilize ( nlsf_q15, book.minimum_q15, book.order );
}

void media::silk_bandwidth_expand_wide ( int32_t* ar, int32_t order, int32_t chirp_q16 ) {
	int32_t chirp_minus_one = chirp_q16 - 65536;

	for ( int32_t i = 0; i < order - 1; i++ ) {
		ar [ i ] = silk_mul_ww ( chirp_q16, ar [ i ] );
		chirp_q16 += silk_round_shift ( chirp_q16 * chirp_minus_one, 16 );
	}

	ar [ order - 1 ] = silk_mul_ww ( chirp_q16, ar [ order - 1 ] );
}

void media::silk_bandwidth_expand ( int16_t* ar, int32_t order, int32_t chirp_q16 ) {
	int32_t chirp_minus_one = chirp_q16 - 65536;

	for ( int32_t i = 0; i < order - 1; i++ ) {
		ar [ i ] = static_cast < int16_t > ( silk_round_shift ( chirp_q16 * ar [ i ], 16 ) );
		chirp_q16 += silk_round_shift ( chirp_q16 * chirp_minus_one, 16 );
	}

	ar [ order - 1 ] = static_cast < int16_t > ( silk_round_shift ( chirp_q16 * ar [ order - 1 ], 16 ) );
}

void media::silk_lpc_fit ( int16_t* out, int32_t* in, int32_t q_out, int32_t q_in, int32_t order ) {
	int32_t i = 0;
	int32_t at = 0;

	for ( ; i < 10; i++ ) {
		int32_t largest = 0;

		for ( int32_t k = 0; k < order; k++ ) {
			int32_t magnitude = in [ k ] < 0 ? -in [ k ] : in [ k ];

			if ( magnitude > largest ) {
				largest = magnitude;
				at = k;
			}
		}

		largest = silk_round_shift ( largest, q_in - q_out );

		if ( largest <= 32767 )
			break;

		largest = largest < 163838 ? largest : 163838;

		int32_t chirp = 65470 - silk_shift_left ( largest - 32767, 14 ) / ( ( largest * ( at + 1 ) ) >> 2 );

		silk_bandwidth_expand_wide ( in, order, chirp );
	}

	if ( i == 10 )
		for ( int32_t k = 0; k < order; k++ ) {
			out [ k ] = static_cast < int16_t > ( silk_saturate16 ( silk_round_shift ( in [ k ], q_in - q_out ) ) );
			in [ k ] = silk_shift_left ( out [ k ], q_in - q_out );
		}
	else
		for ( int32_t k = 0; k < order; k++ )
			out [ k ] = static_cast < int16_t > ( silk_round_shift ( in [ k ], q_in - q_out ) );
}

int32_t media::silk_inverse_gain ( const int16_t* a_q12, int32_t order ) {
	int32_t a [ 16 ] = { };
	int32_t dc = 0;
	int32_t limit = 16773022;

	for ( int32_t k = 0; k < order; k++ ) {
		dc += a_q12 [ k ];
		a [ k ] = silk_shift_left ( a_q12 [ k ], 12 );
	}

	if ( dc >= 4096 )
		return 0;

	int32_t inverse = 1 << 30;
	int32_t k = order - 1;

	for ( ; k > 0; k-- ) {
		if ( a [ k ] > limit || a [ k ] < -limit )
			return 0;

		int32_t reflection = -silk_shift_left ( a [ k ], 7 );
		int32_t first = ( 1 << 30 ) - silk_mul_high ( reflection, reflection );

		inverse = silk_shift_left ( silk_mul_high ( inverse, first ), 2 );

		if ( inverse < 107374 )
			return 0;

		int32_t q = 32 - silk_leading_zeros ( first < 0 ? -first : first );
		int32_t second = silk_inverse ( first, q + 30 );

		for ( int32_t n = 0; n < ( k + 1 ) >> 1; n++ ) {
			int32_t x = a [ n ];
			int32_t y = a [ k - n - 1 ];
			int64_t value = silk_round_shift_wide ( static_cast < int64_t > ( silk_subtract_saturate ( x, static_cast < int32_t > ( silk_round_shift_wide ( static_cast < int64_t > ( y ) * reflection, 31 ) ) ) ) * second, q );

			if ( value > 2147483647 || value < -2147483647 - 1 )
				return 0;

			a [ n ] = static_cast < int32_t > ( value );
			value = silk_round_shift_wide ( static_cast < int64_t > ( silk_subtract_saturate ( y, static_cast < int32_t > ( silk_round_shift_wide ( static_cast < int64_t > ( x ) * reflection, 31 ) ) ) ) * second, q );

			if ( value > 2147483647 || value < -2147483647 - 1 )
				return 0;

			a [ k - n - 1 ] = static_cast < int32_t > ( value );
		}
	}

	if ( a [ k ] > limit || a [ k ] < -limit )
		return 0;

	int32_t reflection = -silk_shift_left ( a [ 0 ], 7 );
	int32_t first = ( 1 << 30 ) - silk_mul_high ( reflection, reflection );

	inverse = silk_shift_left ( silk_mul_high ( inverse, first ), 2 );

	return inverse < 107374 ? 0 : inverse;
}

void media::silk_nlsf_to_lpc ( int16_t* a_q12, const int16_t* nlsf_q15, int32_t order ) {
	const uint8_t ordering16 [ 16 ] = { 0, 15, 8, 7, 4, 11, 12, 3, 2, 13, 10, 5, 6, 9, 14, 1 };
	const uint8_t ordering10 [ 10 ] = { 0, 9, 6, 3, 4, 5, 8, 1, 2, 7 };
	const uint8_t* ordering = order == 16 ? ordering16 : ordering10;
	int32_t cosines [ 16 ] = { };
	int32_t p [ 9 ] = { };
	int32_t q [ 9 ] = { };
	int32_t wide [ 16 ] = { };

	for ( int32_t k = 0; k < order; k++ ) {
		int32_t whole = nlsf_q15 [ k ] >> 8;
		int32_t fraction = nlsf_q15 [ k ] - ( whole << 8 );
		int32_t value = silk_lsfcostab_fix_q12 [ whole ];
		int32_t delta = silk_lsfcostab_fix_q12 [ whole + 1 ] - value;

		cosines [ ordering [ k ] ] = silk_round_shift ( silk_shift_left ( value, 8 ) + delta * fraction, 4 );
	}

	int32_t half = order >> 1;

	for ( int32_t pass = 0; pass < 2; pass++ ) {
		int32_t* out = pass == 0 ? p : q;
		const int32_t* lsf = cosines + pass;

		out [ 0 ] = 1 << 16;
		out [ 1 ] = -lsf [ 0 ];

		for ( int32_t k = 1; k < half; k++ ) {
			int32_t step = lsf [ 2 * k ];

			out [ k + 1 ] = silk_wrap ( static_cast < int64_t > ( silk_shift_left ( out [ k - 1 ], 1 ) ) - silk_round_shift_wide ( static_cast < int64_t > ( step ) * out [ k ], 16 ) );

			for ( int32_t n = k; n > 1; n-- )
				out [ n ] = silk_wrap ( static_cast < int64_t > ( out [ n ] ) + out [ n - 2 ] - silk_round_shift_wide ( static_cast < int64_t > ( step ) * out [ n - 1 ], 16 ) );

			out [ 1 ] -= step;
		}
	}

	for ( int32_t k = 0; k < half; k++ ) {
		int32_t pt = p [ k + 1 ] + p [ k ];
		int32_t qt = q [ k + 1 ] - q [ k ];

		wide [ k ] = -qt - pt;
		wide [ order - k - 1 ] = qt - pt;
	}

	silk_lpc_fit ( a_q12, wide, 12, 17, order );

	for ( int32_t i = 0; silk_inverse_gain ( a_q12, order ) == 0 && i < 16; i++ ) {
		silk_bandwidth_expand_wide ( wide, order, 65536 - silk_shift_left ( 2, i ) );

		for ( int32_t k = 0; k < order; k++ )
			a_q12 [ k ] = static_cast < int16_t > ( silk_round_shift ( wide [ k ], 5 ) );
	}
}

void media::silk_analysis_filter ( int16_t* out, const int16_t* in, const int16_t* b_q12, int32_t length, int32_t order ) {
	for ( int32_t ix = order; ix < length; ix++ ) {
		const int16_t* at = in + ix - 1;
		int32_t sum = silk_mul_bb ( at [ 0 ], b_q12 [ 0 ] );

		for ( int32_t j = 1; j < order; j++ )
			sum = silk_wrap ( static_cast < int64_t > ( sum ) + silk_mul_bb ( at [ -j ], b_q12 [ j ] ) );

		sum = silk_wrap ( static_cast < int64_t > ( silk_shift_left ( at [ 1 ], 12 ) ) - sum );
		out [ ix ] = static_cast < int16_t > ( silk_saturate16 ( silk_round_shift ( sum, 12 ) ) );
	}

	for ( int32_t j = 0; j < order; j++ )
		out [ j ] = 0;
}