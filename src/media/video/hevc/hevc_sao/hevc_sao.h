#pragma once

#include "media/video/hevc/hevc_state/hevc_state.h"

namespace media {
	constexpr int32_t hevc_sao_steps [ 4 ] [ 2 ] [ 2 ] = {
		{ { -1, 0 }, { 1, 0 } },
		{ { 0, -1 }, { 0, 1 } },
		{ { -1, -1 }, { 1, 1 } },
		{ { 1, -1 }, { -1, 1 } }
	};

	bool hevc_sao_reachable ( const hevc_decoder& decoder, int32_t x, int32_t y, int32_t nx, int32_t ny );

	void hevc_sao_block ( hevc_decoder& decoder, int32_t c, int32_t rx, int32_t ry, const hevc_sao& params );

	void hevc_apply_sao ( hevc_decoder& decoder );
}