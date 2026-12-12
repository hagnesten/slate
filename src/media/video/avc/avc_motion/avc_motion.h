#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	void avc_store_motion ( avc_block& block, int32_t list, int32_t x4, int32_t y4, int32_t w4, int32_t h4, int32_t reference, int32_t mx, int32_t my );

	bool avc_neighbor_motion ( const avc_decoder& decoder, int32_t address, int32_t list, int32_t x, int32_t y, int32_t& reference, int32_t& mx, int32_t& my );

	void avc_predict_vector ( const avc_decoder& decoder, int32_t address, int32_t list, int32_t reference, int32_t x4, int32_t y4, int32_t w4, int32_t h4, int32_t& px, int32_t& py );

	void avc_skip_motion ( avc_decoder& decoder, int32_t address );

	int32_t avc_colocated ( const avc_decoder& decoder, int32_t address, int32_t x4, int32_t y4, int32_t& mx, int32_t& my, int32_t& reference, bool& moving, int32_t& scale_kind );

	void avc_spatial_direct ( avc_decoder& decoder, int32_t address, int32_t sub );

	void avc_temporal_direct ( avc_decoder& decoder, int32_t address, int32_t sub );

	void avc_direct_motion ( avc_decoder& decoder, int32_t address, int32_t sub );
}