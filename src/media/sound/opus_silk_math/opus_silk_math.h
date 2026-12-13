#pragma once

#include "base/types/types.h"

namespace media {
	int32_t silk_wrap ( int64_t value );

	int32_t silk_shift_left ( int32_t value, int32_t shift );

	int32_t silk_mul_wb ( int32_t a, int32_t b );

	int32_t silk_mla_wb ( int32_t a, int32_t b, int32_t c );

	int32_t silk_mul_ww ( int32_t a, int32_t b );

	int32_t silk_mla_ww ( int32_t a, int32_t b, int32_t c );

	int32_t silk_mul_bb ( int32_t a, int32_t b );

	int32_t silk_mla_bb ( int32_t a, int32_t b, int32_t c );

	int32_t silk_mul_high ( int32_t a, int32_t b );

	int32_t silk_round_shift ( int32_t value, int32_t shift );

	int64_t silk_round_shift_wide ( int64_t value, int32_t shift );

	int32_t silk_saturate16 ( int32_t value );

	int32_t silk_add_saturate ( int32_t a, int32_t b );

	int32_t silk_subtract_saturate ( int32_t a, int32_t b );

	int32_t silk_limit ( int32_t value, int32_t first, int32_t second );

	int32_t silk_shift_left_saturate ( int32_t value, int32_t shift );

	int32_t silk_leading_zeros ( int32_t value );

	int32_t silk_inverse ( int32_t b, int32_t q );

	int32_t silk_divide ( int32_t a, int32_t b, int32_t q );

	int32_t silk_log_to_linear ( int32_t log_q7 );

	int32_t silk_random ( int32_t seed );
}