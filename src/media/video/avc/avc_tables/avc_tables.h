#pragma once

#include "base/types/types.h"

namespace media {
	extern const int8_t avc_cabac_init [ 4 ] [ 1024 ] [ 2 ];

	extern const uint8_t avc_range_lps [ 64 ] [ 4 ];

	extern const uint8_t avc_next_lps [ 64 ];

	extern const uint8_t avc_next_mps [ 64 ];
}