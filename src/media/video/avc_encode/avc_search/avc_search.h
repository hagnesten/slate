#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	struct avc_motion_result {
		int32_t mx = 0;
		int32_t my = 0;
		int32_t cost = 0;
	};

	int32_t avc_vector_bits ( int32_t value );

	int32_t avc_whole_sad ( const avc_frame& frame, const int32_t* source, int32_t px, int32_t py, int32_t dx, int32_t dy, int32_t limit );

	void avc_predict16 ( const avc_frame& frame, int32_t px, int32_t py, int32_t mx, int32_t my, int32_t* out );

	int32_t avc_quarter_cost ( const avc_frame& frame, const int32_t* source, int32_t px, int32_t py, int32_t mx, int32_t my, int32_t pmx, int32_t pmy, int32_t lambda );

	void avc_search16 ( const avc_frame& frame, const int32_t* source, int32_t px, int32_t py, int32_t pmx, int32_t pmy, int32_t lambda, int32_t range, avc_motion_result& best );
}