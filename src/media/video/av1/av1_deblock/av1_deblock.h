#pragma once

#include "media/video/av1/av1_state/av1_state.h"

namespace media {
	constexpr uint8_t av1_mode_deltas [ 25 ] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 0, 1 };

	int32_t av1_filter_level ( const av1_decoder& decoder, const av1_mi& mi, int32_t plane, int32_t pass );

	void av1_filter_samples ( uint16_t* s, int32_t step, int32_t size, int32_t limit, int32_t blimit, int32_t thresh, int32_t depth );

	void av1_edge_filter ( av1_decoder& decoder, int32_t plane, int32_t pass, int32_t row, int32_t col );

	struct av1_deblock_job {
		av1_decoder* decoder = nullptr;
		int32_t plane = 0;
		int32_t pass = 0;
		int32_t row_step = 1;
		int32_t col_step = 1;
	};

	void av1_deblock_frame ( av1_decoder& decoder );

	void av1_deblock_rows ( void* context, int32_t first, int32_t last );

	void av1_deblock_columns ( void* context, int32_t first, int32_t last );
}