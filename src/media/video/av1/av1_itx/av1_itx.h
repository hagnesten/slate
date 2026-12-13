#pragma once

#include "base/types/types.h"

namespace media {
	int64_t av1_round_shift ( int64_t value, int32_t bits );

	int32_t av1_cos128 ( int32_t angle );

	int32_t av1_sin128 ( int32_t angle );

	int32_t av1_reverse_bits ( int32_t bits, int32_t value );

	void av1_butterfly ( int32_t* t, int32_t a, int32_t b, int32_t angle, bool flip );

	void av1_hadamard ( const int32_t* range, int32_t* t, int32_t a, int32_t b, bool flip );

	void av1_idct ( const int32_t* range, int32_t* t, int32_t n );

	void av1_iadst4 ( int32_t* t );

	void av1_iadst8 ( const int32_t* range, int32_t* t );

	void av1_iadst16 ( const int32_t* range, int32_t* t );

	void av1_iidentity ( int32_t* t, int32_t n );

	void av1_transform_1d ( const int32_t* range, int32_t* t, int32_t n, int32_t kind );

	void av1_inverse_wht ( const int32_t* in, int32_t* out );

	void av1_inverse_transform ( const int32_t* in, int32_t* out, int32_t size, int32_t type, int32_t depth, bool lossless );
}