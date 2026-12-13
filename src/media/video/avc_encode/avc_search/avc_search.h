#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	struct avc_motion_result {
		int32_t mx = 0;
		int32_t my = 0;
		int32_t cost = 0;
	};

	struct avc_area {
		int32_t x = 0;
		int32_t y = 0;
		int32_t w = 16;
		int32_t h = 16;
	};

	int32_t avc_vector_bits ( int32_t value );

	int32_t avc_whole_sad ( const avc_frame& frame, const int32_t* source, int32_t px, int32_t py, int32_t dx, int32_t dy, int32_t limit );

	int32_t avc_area_sad ( const avc_frame& frame, const int32_t* source, const avc_area& area, int32_t px, int32_t py, int32_t dx, int32_t dy, int32_t limit );

	void avc_predict16 ( const avc_frame& frame, int32_t px, int32_t py, int32_t mx, int32_t my, int32_t* out );

	int32_t avc_area_cost ( const avc_frame& frame, const int32_t* source, const avc_area& area, int32_t px, int32_t py, int32_t mx, int32_t my, int32_t pmx, int32_t pmy, int32_t lambda );

	int32_t avc_quarter_cost ( const avc_frame& frame, const int32_t* source, int32_t px, int32_t py, int32_t mx, int32_t my, int32_t pmx, int32_t pmy, int32_t lambda );

	void avc_search_area ( const avc_frame& frame, const int32_t* source, const avc_area& area, int32_t px, int32_t py, int32_t pmx, int32_t pmy, int32_t lambda, int32_t range, avc_motion_result& best );

	void avc_search16 ( const avc_frame& frame, const int32_t* source, int32_t px, int32_t py, int32_t pmx, int32_t pmy, int32_t lambda, int32_t range, avc_motion_result& best );
}