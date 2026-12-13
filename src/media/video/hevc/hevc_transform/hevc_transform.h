#pragma once

#include "media/video/hevc/hevc_state/hevc_state.h"

namespace media {
	constexpr int32_t hevc_dst [ 4 ] [ 4 ] = {
		{ 29, 55, 74, 84 },
		{ 74, 74, 0, -74 },
		{ 84, -29, -74, 55 },
		{ 55, -84, 74, -29 }
	};

	int32_t hevc_scale_factor ( const hevc_scaling& lists, int32_t log2, int32_t matrix, int32_t x, int32_t y );

	void hevc_dequantize ( const hevc_decoder& decoder, const hevc_unit& unit, const hevc_block& block, int32_t qp, int32_t* levels );

	void hevc_inverse_line ( const int32_t* in, int32_t* out, int32_t size, bool dst );

	void hevc_inverse ( const hevc_decoder& decoder, const hevc_unit& unit, const hevc_block& block, int32_t* levels, int32_t* residual );

	void hevc_rdpcm ( int32_t* residual, int32_t size, bool vertical );
}