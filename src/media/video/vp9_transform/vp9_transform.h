#pragma once

#include "base/types/types.h"

namespace media {
	constexpr int64_t vp9_c1 = 16364;

	constexpr int64_t vp9_c2 = 16305;

	constexpr int64_t vp9_c3 = 16207;

	constexpr int64_t vp9_c4 = 16069;

	constexpr int64_t vp9_c5 = 15893;

	constexpr int64_t vp9_c6 = 15679;

	constexpr int64_t vp9_c7 = 15426;

	constexpr int64_t vp9_c8 = 15137;

	constexpr int64_t vp9_c9 = 14811;

	constexpr int64_t vp9_c10 = 14449;

	constexpr int64_t vp9_c11 = 14053;

	constexpr int64_t vp9_c12 = 13623;

	constexpr int64_t vp9_c13 = 13160;

	constexpr int64_t vp9_c14 = 12665;

	constexpr int64_t vp9_c15 = 12140;

	constexpr int64_t vp9_c16 = 11585;

	constexpr int64_t vp9_c17 = 11003;

	constexpr int64_t vp9_c18 = 10394;

	constexpr int64_t vp9_c19 = 9760;

	constexpr int64_t vp9_c20 = 9102;

	constexpr int64_t vp9_c21 = 8423;

	constexpr int64_t vp9_c22 = 7723;

	constexpr int64_t vp9_c23 = 7005;

	constexpr int64_t vp9_c24 = 6270;

	constexpr int64_t vp9_c25 = 5520;

	constexpr int64_t vp9_c26 = 4756;

	constexpr int64_t vp9_c27 = 3981;

	constexpr int64_t vp9_c28 = 3196;

	constexpr int64_t vp9_c29 = 2404;

	constexpr int64_t vp9_c30 = 1606;

	constexpr int64_t vp9_c31 = 804;

	constexpr int64_t vp9_sin1 = 5283;

	constexpr int64_t vp9_sin2 = 9929;

	constexpr int64_t vp9_sin3 = 13377;

	constexpr int64_t vp9_sin4 = 15212;

	int32_t vp9_round14 ( int64_t value );

	void vp9_idct4 ( const int32_t* in, int32_t* out );

	void vp9_iadst4 ( const int32_t* in, int32_t* out );

	void vp9_idct8 ( const int32_t* in, int32_t* out );

	void vp9_iadst8 ( const int32_t* in, int32_t* out );

	void vp9_idct16 ( const int32_t* in, int32_t* out );

	void vp9_iadst16 ( const int32_t* in, int32_t* out );

	void vp9_idct32 ( const int32_t* in, int32_t* out );

	void vp9_walsh_add ( const int32_t* in, uint16_t* out, int32_t stride, int32_t depth );

	void vp9_inverse_add ( const int32_t* in, int32_t size, int32_t type, uint16_t* out, int32_t stride, int32_t depth );
}