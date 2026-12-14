#pragma once

#include "media/video/av1/av1_state/av1_state.h"

namespace media {
	constexpr int32_t av1_edge_pad = 16;

	constexpr int32_t av1_edge_size = av1_edge_pad + 2 * 128 + 32;

	bool av1_smooth_mode ( int32_t mode );

	bool av1_smooth_at ( av1_decoder& decoder, int32_t row, int32_t col, int32_t plane );

	int32_t av1_filter_type ( av1_decoder& decoder, av1_lane& lane, int32_t plane );

	int32_t av1_edge_strength ( int32_t w, int32_t h, int32_t type, int32_t delta );

	bool av1_edge_upsample ( int32_t w, int32_t h, int32_t type, int32_t delta );

	void av1_filter_edge ( uint16_t* edge, int32_t count, int32_t strength );

	void av1_upsample_edge ( uint16_t* edge, int32_t count, int32_t depth );

	void av1_predict_directional ( uint16_t* out, int32_t stride, int32_t w, int32_t h, const uint16_t* above, const uint16_t* left, int32_t angle, int32_t up_above, int32_t up_left );

	void av1_predict_smooth ( uint16_t* out, int32_t stride, int32_t log2w, int32_t log2h, const uint16_t* above, const uint16_t* left, int32_t mode );

	void av1_predict_paeth ( uint16_t* out, int32_t stride, int32_t w, int32_t h, const uint16_t* above, const uint16_t* left );

	void av1_predict_dc ( uint16_t* out, int32_t stride, int32_t log2w, int32_t log2h, const uint16_t* above, const uint16_t* left, bool have_above, bool have_left, int32_t depth );

	void av1_predict_filter ( uint16_t* out, int32_t stride, int32_t w, int32_t h, const uint16_t* above, const uint16_t* left, int32_t mode, int32_t depth );

	void av1_predict_intra ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t x, int32_t y, bool have_left, bool have_above, bool have_above_right, bool have_below_left, int32_t mode, int32_t log2w, int32_t log2h );

	void av1_predict_palette ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t start_x, int32_t start_y, int32_t x, int32_t y, int32_t size );

	void av1_predict_cfl ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t start_x, int32_t start_y, int32_t size );
}