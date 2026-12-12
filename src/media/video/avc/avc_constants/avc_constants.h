#pragma once

#include "base/types/types.h"

namespace media {
	extern const uint8_t avc_scan4 [ 2 ] [ 16 ];

	extern const uint8_t avc_scan8 [ 2 ] [ 64 ];

	extern const uint8_t avc_default4 [ 2 ] [ 16 ];

	extern const uint8_t avc_default8 [ 2 ] [ 64 ];

	extern const uint8_t avc_chroma_qp [ 52 ];

	extern const uint8_t avc_alpha [ 52 ];

	extern const uint8_t avc_beta [ 52 ];

	extern const uint8_t avc_tc0 [ 52 ] [ 3 ];

	extern const uint8_t avc_cbp_intra [ 48 ];

	extern const uint8_t avc_cbp_inter [ 48 ];

	extern const uint8_t avc_cbp_mono_intra [ 16 ];

	extern const uint8_t avc_cbp_mono_inter [ 16 ];

	extern const uint8_t avc_dc422_size [ 36 ];

	extern const uint8_t avc_dc422_code [ 36 ];

	extern const uint8_t avc_zeros422_size [ 7 ] [ 8 ];

	extern const uint8_t avc_zeros422_code [ 7 ] [ 8 ];

	extern const uint8_t avc_norm4 [ 6 ] [ 3 ];

	extern const uint8_t avc_norm8 [ 6 ] [ 6 ];

	extern const uint8_t avc_block_x [ 16 ];

	extern const uint8_t avc_block_y [ 16 ];
}