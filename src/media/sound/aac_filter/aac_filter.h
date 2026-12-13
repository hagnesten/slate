#pragma once

#include "base/list/list.h"

namespace media {
	constexpr int32_t aac_frame_lines = 1024;

	constexpr int32_t aac_short_lines = 128;

	constexpr int32_t aac_only_long = 0;

	constexpr int32_t aac_long_start = 1;

	constexpr int32_t aac_eight_short = 2;

	constexpr int32_t aac_long_stop = 3;

	struct aac_transform {
		int32_t lines = 0;
		base::list < float > turn_re;
		base::list < float > turn_im;
		base::list < float > pre_re;
		base::list < float > pre_im;
		base::list < float > post_re;
		base::list < float > post_im;
		base::list < int32_t > reverse;
		base::list < float > work_re;
		base::list < float > work_im;
		base::list < float > folded;
	};

	struct aac_bank {
		aac_transform long_transform;
		aac_transform short_transform;
		float sine_long [ aac_frame_lines ] = { };
		float sine_short [ aac_short_lines ] = { };
		float kaiser_long [ aac_frame_lines ] = { };
		float kaiser_short [ aac_short_lines ] = { };
		float block [ 2 * aac_frame_lines ] = { };
		float piece [ 2 * aac_short_lines ] = { };
	};

	struct aac_history {
		float overlap [ aac_frame_lines ] = { };
		int32_t shape = 0;
	};

	void aac_transform_prepare ( aac_transform& into, int32_t lines );

	void aac_fourier ( aac_transform& with );

	void aac_inverse ( aac_transform& with, const float* in, float* out, float scale );

	void aac_forward ( aac_transform& with, const float* in, float* out, float scale );

	void aac_kaiser ( float* window, int32_t half, double alpha );

	void aac_bank_prepare ( aac_bank& bank );

	void aac_bank_run ( aac_bank& bank, aac_history& history, int32_t sequence, int32_t shape, const float* spectrum, float* out );
}