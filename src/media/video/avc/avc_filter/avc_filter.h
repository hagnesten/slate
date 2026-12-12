#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	bool avc_coefficients_at ( const avc_decoder& decoder, int32_t address, int32_t x, int32_t y );

	int32_t avc_strength ( const avc_decoder& decoder, int32_t q_address, int32_t xq, int32_t yq, int32_t p_address, int32_t xp, int32_t yp, bool edge );

	void avc_filter_samples ( uint16_t* samples, int32_t step, int32_t strength, int32_t alpha, int32_t beta, int32_t tc0, bool chroma_style, int32_t depth );

	void avc_filter_edge ( avc_decoder& decoder, int32_t address, int32_t plane, bool vertical, int32_t edge );

	void avc_filter_picture ( avc_decoder& decoder );
}