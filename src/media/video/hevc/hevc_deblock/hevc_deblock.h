#pragma once

#include "media/video/hevc/hevc_state/hevc_state.h"

namespace media {
	int32_t hevc_motion_strength ( const hevc_motion& p, const hevc_motion& q );

	void hevc_strengths ( hevc_decoder& decoder );

	const hevc_filter_slice& hevc_filter_of ( const hevc_decoder& decoder, int32_t x, int32_t y );

	void hevc_luma_edge ( hevc_decoder& decoder, bool vertical, int32_t x, int32_t y, int32_t strength );

	void hevc_chroma_edge ( hevc_decoder& decoder, int32_t c, bool vertical, int32_t x, int32_t y, int32_t length, int32_t strength );

	void hevc_deblock ( hevc_decoder& decoder );
}