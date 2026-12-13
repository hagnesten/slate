#pragma once

#include "media/video/vp9/vp9.h"

namespace media {
	void vp9_intra_edges ( const vp9_frame& frame, int32_t plane, int32_t x, int32_t y, int32_t size, int32_t mode, bool top, bool left, bool right, int32_t width, int32_t height, int32_t* above, int32_t* side );

	void vp9_intra_fill ( int32_t mode, int32_t size, bool top, bool left, const int32_t* above, const int32_t* side, int32_t depth, uint16_t* out, int32_t stride );

	void vp9_intra_predict ( vp9_frame& frame, int32_t plane, int32_t x, int32_t y, int32_t tx, int32_t mode, bool top, bool left, bool right, int32_t width, int32_t height );
}