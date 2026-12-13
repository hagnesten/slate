#pragma once

#include "base/types/types.h"

namespace media {
	constexpr int32_t av1_block_4x4 = 0;

	constexpr int32_t av1_block_8x8 = 3;

	constexpr int32_t av1_block_32x32 = 9;

	constexpr int32_t av1_block_64x64 = 12;

	constexpr int32_t av1_block_128x128 = 15;

	constexpr int32_t av1_partition_none = 0;

	constexpr int32_t av1_partition_horz = 1;

	constexpr int32_t av1_partition_vert = 2;

	constexpr int32_t av1_partition_split = 3;

	constexpr int32_t av1_partition_horz_a = 4;

	constexpr int32_t av1_partition_horz_b = 5;

	constexpr int32_t av1_partition_vert_a = 6;

	constexpr int32_t av1_partition_vert_b = 7;

	constexpr int32_t av1_partition_horz_4 = 8;

	constexpr int32_t av1_partition_vert_4 = 9;

	constexpr int32_t av1_dc_pred = 0;

	constexpr int32_t av1_v_pred = 1;

	constexpr int32_t av1_h_pred = 2;

	constexpr int32_t av1_d45_pred = 3;

	constexpr int32_t av1_d67_pred = 8;

	constexpr int32_t av1_smooth_pred = 9;

	constexpr int32_t av1_smooth_v_pred = 10;

	constexpr int32_t av1_smooth_h_pred = 11;

	constexpr int32_t av1_paeth_pred = 12;

	constexpr int32_t av1_cfl_pred = 13;

	constexpr int32_t av1_nearest_mv = 13;

	constexpr int32_t av1_near_mv = 14;

	constexpr int32_t av1_global_mv = 15;

	constexpr int32_t av1_new_mv = 16;

	constexpr int32_t av1_nearest_nearest = 17;

	constexpr int32_t av1_near_near = 18;

	constexpr int32_t av1_nearest_new = 19;

	constexpr int32_t av1_new_nearest = 20;

	constexpr int32_t av1_near_new = 21;

	constexpr int32_t av1_new_near = 22;

	constexpr int32_t av1_global_global = 23;

	constexpr int32_t av1_new_new = 24;

	constexpr int32_t av1_simple = 0;

	constexpr int32_t av1_obmc = 1;

	constexpr int32_t av1_local_warp = 2;

	constexpr int32_t av1_compound_wedge = 0;

	constexpr int32_t av1_compound_diffwtd = 1;

	constexpr int32_t av1_compound_average = 2;

	constexpr int32_t av1_compound_intra = 3;

	constexpr int32_t av1_compound_distance = 4;

	constexpr uint8_t av1_partition_subsize [ 10 ] [ 22 ] = {
		{ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21 },
		{ 255, 255, 255, 2, 255, 255, 5, 255, 255, 8, 255, 255, 11, 255, 255, 14, 255, 255, 255, 255, 255, 255 },
		{ 255, 255, 255, 1, 255, 255, 4, 255, 255, 7, 255, 255, 10, 255, 255, 13, 255, 255, 255, 255, 255, 255 },
		{ 255, 255, 255, 0, 255, 255, 3, 255, 255, 6, 255, 255, 9, 255, 255, 12, 255, 255, 255, 255, 255, 255 },
		{ 255, 255, 255, 2, 255, 255, 5, 255, 255, 8, 255, 255, 11, 255, 255, 14, 255, 255, 255, 255, 255, 255 },
		{ 255, 255, 255, 2, 255, 255, 5, 255, 255, 8, 255, 255, 11, 255, 255, 14, 255, 255, 255, 255, 255, 255 },
		{ 255, 255, 255, 1, 255, 255, 4, 255, 255, 7, 255, 255, 10, 255, 255, 13, 255, 255, 255, 255, 255, 255 },
		{ 255, 255, 255, 1, 255, 255, 4, 255, 255, 7, 255, 255, 10, 255, 255, 13, 255, 255, 255, 255, 255, 255 },
		{ 255, 255, 255, 255, 255, 255, 17, 255, 255, 19, 255, 255, 21, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
		{ 255, 255, 255, 255, 255, 255, 16, 255, 255, 18, 255, 255, 20, 255, 255, 255, 255, 255, 255, 255, 255, 255 }
	};

	constexpr uint8_t av1_size_group [ 22 ] = { 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 0, 0, 1, 1, 2, 2 };

	constexpr uint8_t av1_max_tx_rect [ 22 ] = { 0, 5, 6, 1, 7, 8, 2, 9, 10, 3, 11, 12, 4, 4, 4, 4, 13, 14, 15, 16, 17, 18 };

	constexpr uint8_t av1_max_tx_depth [ 22 ] = { 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 4, 4, 4, 2, 2, 3, 3, 4, 4 };

	constexpr uint8_t av1_split_tx [ 19 ] = { 0, 0, 1, 2, 3, 0, 0, 1, 1, 2, 2, 3, 3, 5, 6, 7, 8, 9, 10 };

	constexpr uint8_t av1_intra_mode_context [ 13 ] = { 0, 1, 2, 3, 4, 4, 4, 4, 3, 0, 1, 2, 0 };

	constexpr uint8_t av1_compound_mode_ctx [ 3 ] [ 5 ] = { { 0, 1, 1, 1, 1 }, { 1, 2, 3, 4, 4 }, { 4, 4, 5, 6, 7 } };

	constexpr uint8_t av1_wedge_bits [ 22 ] = { 0, 0, 0, 4, 4, 4, 4, 4, 4, 4, 0, 0, 0, 0, 0, 0, 0, 0, 4, 4, 0, 0 };

	constexpr int8_t av1_palette_context [ 9 ] = { -1, -1, 0, -1, -1, 4, 3, 2, 1 };

	constexpr uint16_t av1_wedge_flips [ 22 ] = { 0, 0, 0, 0xbbff, 0xbbef, 0xbbef, 0xbbff, 0xbbef, 0xbbef, 0xbbff, 0, 0, 0, 0, 0, 0, 0, 0, 0xbaef, 0xabef, 0, 0 };

	constexpr uint8_t av1_wedge_odd [ 8 ] = { 1, 2, 6, 18, 37, 53, 60, 63 };

	constexpr uint8_t av1_wedge_even [ 8 ] = { 1, 4, 11, 27, 46, 58, 62, 63 };

	constexpr uint8_t av1_wedge_vertical [ 8 ] = { 0, 2, 7, 21, 43, 57, 62, 64 };

	constexpr uint8_t av1_dist_weights [ 4 ] [ 2 ] = { { 2, 3 }, { 2, 5 }, { 2, 7 }, { 1, 31 } };

	constexpr uint8_t av1_dist_lookup [ 4 ] [ 2 ] = { { 9, 7 }, { 11, 5 }, { 12, 4 }, { 13, 3 } };

	constexpr int32_t av1_mode_angle [ 13 ] = { 0, 90, 180, 45, 135, 113, 157, 203, 67, 0, 0, 0, 0 };

	constexpr uint8_t av1_subsampled [ 22 ] [ 2 ] [ 2 ] = {
		{ { 0, 0 }, { 0, 0 } }, { { 1, 0 }, { 255, 0 } }, { { 2, 255 }, { 0, 0 } }, { { 3, 2 }, { 1, 0 } },
		{ { 4, 3 }, { 255, 1 } }, { { 5, 255 }, { 3, 2 } }, { { 6, 5 }, { 4, 3 } }, { { 7, 6 }, { 255, 4 } },
		{ { 8, 255 }, { 6, 5 } }, { { 9, 8 }, { 7, 6 } }, { { 10, 9 }, { 255, 7 } }, { { 11, 255 }, { 9, 8 } },
		{ { 12, 11 }, { 10, 9 } }, { { 13, 12 }, { 255, 10 } }, { { 14, 255 }, { 12, 11 } }, { { 15, 14 }, { 13, 12 } },
		{ { 16, 1 }, { 255, 1 } }, { { 17, 255 }, { 2, 2 } }, { { 18, 4 }, { 255, 16 } }, { { 19, 255 }, { 5, 17 } },
		{ { 20, 7 }, { 255, 18 } }, { { 21, 255 }, { 8, 19 } }
	};

	constexpr uint8_t av1_tx_size_sqr [ 19 ] = { 0, 1, 2, 3, 4, 0, 0, 1, 1, 2, 2, 3, 3, 0, 0, 1, 1, 2, 2 };

	constexpr uint8_t av1_tx_size_sqr_up [ 19 ] = { 0, 1, 2, 3, 4, 1, 1, 2, 2, 3, 3, 4, 4, 2, 2, 3, 3, 4, 4 };
}