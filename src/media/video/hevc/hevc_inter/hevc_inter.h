#pragma once

#include "media/video/hevc/hevc_state/hevc_state.h"

namespace media {
	void hevc_interpolate ( const hevc_picture& reference, int32_t c, int32_t x, int32_t y, int32_t width, int32_t height, int32_t mvx, int32_t mvy, int32_t* out );

	void hevc_weigh ( hevc_decoder& decoder, int32_t c, int32_t x, int32_t y, int32_t width, int32_t height, const hevc_motion& motion );

	void hevc_inter_predict ( hevc_decoder& decoder, int32_t x, int32_t y, int32_t width, int32_t height, const hevc_motion& motion );
}