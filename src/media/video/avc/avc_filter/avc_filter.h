#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	struct avc_filter_job {
		avc_decoder* decoder = nullptr;
		int32_t columns = 0;
		base::list < int32_t > done;
	};

	constexpr int32_t avc_filter_gap = 16;

	bool avc_coefficients_at ( const avc_decoder& decoder, int32_t address, int32_t x, int32_t y );

	bool avc_apart ( const int32_t* a, const int32_t* b, int32_t limit );

	int32_t avc_strength ( const avc_decoder& decoder, int32_t q_address, int32_t xq, int32_t yq, int32_t p_address, int32_t xp, int32_t yp, bool edge, bool vertical );

	void avc_filter_samples ( uint16_t* samples, int32_t step, int32_t strength, int32_t alpha, int32_t beta, int32_t tc0, bool chroma_style, int32_t depth );

	void avc_filter_edge ( avc_decoder& decoder, int32_t address, int32_t plane, bool vertical, int32_t edge, bool field_mode );

	bool avc_filter_calm ( const avc_decoder& decoder, int32_t address );

	bool avc_filter_same ( const avc_decoder& decoder, int32_t address, int32_t other );

	void avc_filter_block ( avc_decoder& decoder, int32_t address );

	void avc_filter_rows ( void* context, int32_t first, int32_t last );

	void avc_filter_picture ( avc_decoder& decoder );
}