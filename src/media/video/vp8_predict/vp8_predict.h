#pragma once

#include "base/types/types.h"

namespace media {
	uint8_t vp8_clip ( int32_t value );

	uint8_t vp8_avg2 ( int32_t a, int32_t b );

	uint8_t vp8_avg3 ( int32_t a, int32_t b, int32_t c );

	void vp8_predict_square ( uint8_t* at, int32_t stride, int32_t size, int32_t mode, bool top, bool left );

	void vp8_predict_sub ( uint8_t* at, int32_t stride, int32_t mode, const uint8_t* above, const uint8_t* side, uint8_t corner );

	void vp8_idct_add ( const int16_t* in, uint8_t* at, int32_t stride );

	void vp8_walsh ( const int16_t* in, int16_t* out );
}