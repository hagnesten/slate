#pragma once

#include "media/video/vp9/vp9.h"

namespace media {
	int32_t vp9_plane_width ( const vp9_frame& frame, int32_t plane );

	int32_t vp9_plane_height ( const vp9_frame& frame, int32_t plane );

	void vp9_inter_block ( const vp9_frame& reference, int32_t plane, int32_t x, int32_t y, int32_t sub_x, int32_t sub_y, int32_t step_x, int32_t step_y, int32_t width, int32_t height, int32_t filter, bool average, uint16_t* out, int32_t stride, int32_t depth );

	vp9_mv vp9_split_mv ( const vp9_block& info, int32_t ref, int32_t block, int32_t ss_x, int32_t ss_y );

	void vp9_predict_inter ( vp9_decoder& with, vp9_lane& lane, const vp9_block& info, int32_t mi_row, int32_t mi_col );
}