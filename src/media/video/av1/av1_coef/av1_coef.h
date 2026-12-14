#pragma once

#include "media/video/av1/av1_state/av1_state.h"

namespace media {
	constexpr uint8_t av1_tx_to_block [ 19 ] = { 0, 3, 6, 9, 12, 1, 2, 4, 5, 7, 8, 10, 11, 16, 17, 18, 19, 20, 21 };

	constexpr uint8_t av1_tx_class [ 16 ] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 1, 2, 1, 2, 1 };

	constexpr int8_t av1_tx_set_index [ 2 ] [ 6 ] = { { 0, -1, 2, 1, -1, -1 }, { 0, 3, -1, -1, 2, 1 } };

	constexpr uint8_t av1_tx_set_count [ 6 ] = { 1, 2, 5, 7, 12, 16 };

	constexpr uint8_t av1_tx_inverse [ 6 ] [ 16 ] = {
		{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
		{ 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
		{ 9, 0, 3, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
		{ 9, 0, 10, 11, 3, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
		{ 9, 10, 11, 0, 1, 2, 4, 5, 3, 6, 7, 8, 0, 0, 0, 0 },
		{ 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 4, 5, 3, 6, 7, 8 }
	};

	constexpr uint16_t av1_tx_used [ 6 ] = { 0x0001, 0x0201, 0x020f, 0x0e0f, 0x0fff, 0xffff };

	constexpr uint8_t av1_intra_tx_type [ 13 ] = { 0, 1, 2, 0, 3, 1, 2, 2, 1, 3, 1, 2, 3 };

	constexpr uint8_t av1_filter_intra_dir [ 5 ] = { 0, 1, 2, 6, 0 };

	constexpr int8_t av1_dc_sign_contexts [ 65 ] = {
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2
	};

	constexpr uint8_t av1_skip_contexts [ 5 ] [ 5 ] = { { 1, 2, 2, 2, 3 }, { 2, 4, 4, 4, 5 }, { 2, 4, 4, 4, 5 }, { 2, 4, 4, 4, 5 }, { 3, 5, 5, 5, 6 } };

	constexpr int16_t av1_eob_start [ 12 ] = { 0, 1, 2, 3, 5, 9, 17, 33, 65, 129, 257, 513 };

	constexpr int16_t av1_eob_bits [ 12 ] = { 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };

	constexpr int8_t av1_nz_1d [ 32 ] = { 26, 31, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36 };

	int32_t av1_tx_set ( int32_t size, bool inter, bool reduced );

	const int16_t* av1_scan ( int32_t size, int32_t type );

	int32_t av1_qm_offset ( int32_t size );

	int32_t av1_adjusted_tx ( int32_t size );

	int32_t av1_compute_tx_type ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t size, int32_t block_x, int32_t block_y );

	void av1_read_tx_type ( av1_decoder& decoder, av1_lane& lane, int32_t size, int32_t block_x, int32_t block_y );

	int32_t av1_lower_context ( const uint8_t* levels, int32_t index, int32_t bhl, int32_t size, int32_t type_class );

	int32_t av1_range_context ( const uint8_t* levels, int32_t index, int32_t bhl, int32_t type_class );

	int32_t av1_golomb ( av1_decoder& decoder, av1_lane& lane );

	int32_t av1_coeffs ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t x4, int32_t y4, int32_t size, int32_t block_x, int32_t block_y );
}