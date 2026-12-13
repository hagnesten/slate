#pragma once

#include "media/video/hevc/hevc_state/hevc_state.h"

namespace media {
	bool hevc_available ( const hevc_decoder& decoder, int32_t x, int32_t y, int32_t nx, int32_t ny );

	hevc_cell& hevc_cell_at ( hevc_decoder& decoder, int32_t x, int32_t y );

	const hevc_cell& hevc_cell_at ( const hevc_decoder& decoder, int32_t x, int32_t y );

	void hevc_gather_references ( hevc_decoder& decoder, int32_t c, int32_t x, int32_t y, int32_t size, int32_t* references );

	void hevc_filter_references ( const hevc_decoder& decoder, int32_t c, int32_t size, int32_t mode, int32_t* references );

	void hevc_predict_intra ( hevc_decoder& decoder, const hevc_unit& unit, int32_t c, int32_t x, int32_t y, int32_t log2, int32_t mode );
}