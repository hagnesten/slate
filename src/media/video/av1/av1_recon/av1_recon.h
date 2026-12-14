#pragma once

#include "media/video/av1/av1_state/av1_state.h"

namespace media {
	uint8_t& av1_decoded_at ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t row, int32_t col );

	void av1_clear_decoded ( av1_decoder& decoder, av1_lane& lane, int32_t row, int32_t col, int32_t size4 );

	int32_t av1_plane_tx_size ( const av1_decoder& decoder, const av1_lane& lane, int32_t plane, int32_t size );

	int32_t av1_find_tx_size ( int32_t w, int32_t h );

	void av1_reconstruct ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t x, int32_t y, int32_t size );

	void av1_transform_block ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t base_x, int32_t base_y, int32_t size, int32_t x, int32_t y );

	void av1_transform_tree ( av1_decoder& decoder, av1_lane& lane, int32_t start_x, int32_t start_y, int32_t w, int32_t h );

	void av1_compute_prediction ( av1_decoder& decoder, av1_lane& lane );

	void av1_residual ( av1_decoder& decoder, av1_lane& lane );
}