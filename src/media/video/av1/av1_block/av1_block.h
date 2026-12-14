#pragma once

#include "media/video/av1/av1_state/av1_state.h"

namespace media {
	void av1_read_tx_size ( av1_decoder& decoder, av1_lane& lane, bool allow_select );

	int32_t av1_tx_context ( av1_decoder& decoder, av1_lane& lane );

	void av1_read_var_tx ( av1_decoder& decoder, av1_lane& lane, int32_t row, int32_t col, int32_t size, int32_t depth );

	void av1_block_tx_size ( av1_decoder& decoder, av1_lane& lane );

	int32_t av1_color_context ( const uint8_t* map, int32_t stride, int32_t row, int32_t col, int32_t count, uint8_t* order );

	void av1_palette_tokens ( av1_decoder& decoder, av1_lane& lane );

	void av1_reset_block_context ( av1_decoder& decoder, av1_lane& lane );

	void av1_store_block ( av1_decoder& decoder, av1_lane& lane );

	void av1_decode_block ( av1_decoder& decoder, av1_lane& lane, int32_t row, int32_t col, int32_t size, int32_t partition );

	int32_t av1_read_partition ( av1_decoder& decoder, av1_lane& lane, int32_t row, int32_t col, int32_t size, bool has_rows, bool has_cols );

	void av1_decode_partition ( av1_decoder& decoder, av1_lane& lane, int32_t row, int32_t col, int32_t size );
}