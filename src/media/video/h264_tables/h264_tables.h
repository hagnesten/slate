#pragma once

#include "base/types/types.h"

namespace media {
	extern const uint8_t h264_token_size [ 4 ] [ 68 ];

	extern const uint8_t h264_token_code [ 4 ] [ 68 ];

	extern const uint8_t h264_small_token_size [ 20 ];

	extern const uint8_t h264_small_token_code [ 20 ];

	extern const uint8_t h264_zeros_size [ 15 ] [ 16 ];

	extern const uint8_t h264_zeros_code [ 15 ] [ 16 ];

	extern const uint8_t h264_small_zeros_size [ 3 ] [ 4 ];

	extern const uint8_t h264_small_zeros_code [ 3 ] [ 4 ];

	extern const uint8_t h264_run_size [ 7 ] [ 16 ];

	extern const uint8_t h264_run_code [ 7 ] [ 16 ];

	extern const int32_t h264_forward_scale [ 6 ] [ 3 ];

	extern const int32_t h264_back_scale [ 6 ] [ 3 ];

	extern const uint8_t h264_zigzag [ 16 ];

	extern const uint8_t h264_block_x [ 16 ];

	extern const uint8_t h264_block_y [ 16 ];

	extern const uint8_t h264_color_step [ 52 ];
}