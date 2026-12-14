#pragma once

#include "media/video/av1/av1_state/av1_state.h"

namespace media {
	struct av1_motion_start {
		int32_t x = 0;
		int32_t y = 0;
		int32_t step_x = 1024;
		int32_t step_y = 1024;
	};

	struct av1_rounding {
		int32_t first = 3;
		int32_t second = 11;
		int32_t post = 0;
	};

	av1_rounding av1_round_bits ( int32_t depth, bool compound );

	const av1_frame* av1_reference ( const av1_decoder& decoder, int32_t ref, bool intrabc );

	av1_motion_start av1_scale_motion ( const av1_decoder& decoder, const av1_frame& reference, int32_t plane, int32_t x, int32_t y, const int16_t* mv );

	int32_t av1_filter_index ( int32_t filter, int32_t size );

	void av1_block_inter ( av1_decoder& decoder, av1_lane& lane, const av1_frame& reference, int32_t plane, const av1_motion_start& start, int32_t w, int32_t h, const int32_t* filters, const av1_rounding& rounding, int32_t* out, int32_t stride );

	void av1_block_inter_inside ( const uint16_t* pixels, int32_t ref_stride, const int16_t* kx, const int16_t* ky, int32_t w, int32_t h, const av1_rounding& rounding, int32_t* middle, int32_t* out, int32_t stride );

	bool av1_shear ( const int32_t* params, int32_t* shear );

	void av1_block_warp ( av1_decoder& decoder, const av1_frame& reference, int32_t plane, const int32_t* params, const int32_t* shear, int32_t x, int32_t y, int32_t i8, int32_t j8, int32_t w, int32_t h, const av1_rounding& rounding, int32_t* out, int32_t stride );

	int32_t av1_divisor ( uint64_t value, int32_t& shift );

	void av1_warp_estimate ( av1_decoder& decoder, av1_lane& lane );

	int32_t av1_wedge_master ( int32_t direction, int32_t row, int32_t col );

	int32_t av1_wedge_mask ( int32_t size, int32_t sign, int32_t index, int32_t row, int32_t col );

	void av1_distance_weights ( const av1_decoder& decoder, const av1_lane& lane, int32_t& forward, int32_t& backward );

	void av1_build_mask ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t w, int32_t h );

	void av1_predict_inter ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t x, int32_t y, int32_t w, int32_t h, int32_t cand_row, int32_t cand_col );

	void av1_predict_overlap ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t cand_row, int32_t cand_col, int32_t x4, int32_t y4, int32_t w, int32_t h, const uint8_t* mask, bool above );

	void av1_overlapped ( av1_decoder& decoder, av1_lane& lane, int32_t plane );

	void av1_inter_prediction ( av1_decoder& decoder, av1_lane& lane );
}