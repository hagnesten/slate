#pragma once

#include "base/types/types.h"

namespace media {
	struct silk_resampler {
		int32_t iir [ 6 ] = { };
		int16_t fir [ 8 ] = { };
		int16_t delay [ 48 ] = { };
		bool copy = true;
		int32_t batch = 0;
		int32_t inverse_ratio_q16 = 0;
		int32_t in_khz = 0;
		int32_t out_khz = 0;
		int32_t input_delay = 0;
	};

	void silk_resampler_prepare ( silk_resampler& into, int32_t rate_in, int32_t rate_out );

	void silk_upsample_twice ( int32_t* state, int16_t* out, const int16_t* in, int32_t length );

	int16_t* silk_interpolate ( int16_t* out, const int16_t* buffer, int32_t max_index_q16, int32_t step_q16 );

	void silk_resample_block ( silk_resampler& with, int16_t* out, const int16_t* in, int32_t length );

	void silk_resample ( silk_resampler& with, int16_t* out, const int16_t* in, int32_t length );
}