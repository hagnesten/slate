#pragma once

#include "media/video/vp9/vp9.h"

namespace media {
	struct vp9_limits {
		uint8_t level [ 8 ] [ 4 ] [ 2 ] = { };
		int32_t inside [ 64 ] = { };
		int32_t edge [ 64 ] = { };
		int32_t variance [ 64 ] = { };
	};

	struct vp9_loop_job {
		vp9_decoder* with = nullptr;
		const vp9_limits* limits = nullptr;
		int32_t* done = nullptr;
		int32_t columns = 0;
	};

	void vp9_loop_rows ( void* context, int32_t first, int32_t last );

	void vp9_filter_line ( uint16_t* s, int32_t step, int32_t size, int32_t level, const vp9_limits& limits, int32_t depth );

	void vp9_filter_edge ( uint16_t* s, int32_t step, int32_t pitch, int32_t size, int32_t level, const vp9_limits& limits, int32_t depth );

	int32_t vp9_uv_tx ( const vp9_block& info, int32_t ss_x, int32_t ss_y );

	void vp9_limits_setup ( const vp9_decoder& with, vp9_limits& limits );

	void vp9_filter_plane ( vp9_decoder& with, const vp9_limits& limits, int32_t plane, int32_t mi_row, int32_t mi_col );

	void vp9_loop_filter ( vp9_decoder& with );
}