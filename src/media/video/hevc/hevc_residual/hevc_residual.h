#pragma once

#include "media/video/hevc/hevc_state/hevc_state.h"

namespace media {
	int32_t hevc_scan_index ( const hevc_decoder& decoder, const hevc_unit& unit, const hevc_block& block );

	int32_t hevc_significant_context ( const hevc_block& block, int32_t scan, int32_t xc, int32_t yc, int32_t xs, int32_t ys, int32_t previous, bool skip_context );

	int32_t hevc_remaining ( hevc_decoder& decoder, int32_t rice );

	bool hevc_residual_coding ( hevc_decoder& decoder, const hevc_unit& unit, hevc_block& block );
}