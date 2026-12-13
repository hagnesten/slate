#pragma once

#include "media/video/vp9/vp9.h"

namespace media {
	void vp9_probs_defaults ( vp9_probs& into );

	void vp9_diff_update ( vp8_bools& from, uint8_t& prob );

	void vp9_mv_update ( vp8_bools& from, uint8_t& prob );

	bool vp9_compressed_header ( vp9_decoder& into, const uint8_t* data, int64_t size );

	uint8_t vp9_merge ( uint8_t before, uint32_t zero, uint32_t one, uint32_t saturate, uint32_t factor );

	uint8_t vp9_merge_mode ( uint8_t before, uint32_t zero, uint32_t one );

	uint32_t vp9_merge_tree ( const int8_t* tree, int32_t at, const uint8_t* before, const uint32_t* counts, uint8_t* probs );

	void vp9_adapt_coefficients ( vp9_decoder& into );

	void vp9_adapt_modes ( vp9_decoder& into );

	void vp9_adapt_motion ( vp9_decoder& into );
}