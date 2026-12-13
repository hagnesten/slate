#pragma once

#include "media/video/av1/av1_state/av1_state.h"

namespace media {
	void av1_superres_row ( const uint16_t* in, uint16_t* out, int32_t in_width, int32_t out_width, int32_t limit, int32_t depth );

	void av1_superres_frame ( av1_decoder& decoder, av1_frame& frame );
}