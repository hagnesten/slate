#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	void avc_switched_chroma ( avc_decoder& decoder, int32_t address, const int32_t* blue, const int32_t* red, bool switching );

	int32_t avc_scale_kind ( int32_t i, int32_t j );

	int32_t avc_requantize ( int32_t value, int32_t qs, int32_t i, int32_t j, int32_t extra );

	int32_t avc_dequantize ( int32_t level, int32_t qp, int32_t i, int32_t j );

	void avc_forward4 ( const int32_t* samples, int32_t* out );

	void avc_rebuild4 ( const int32_t* levels, int32_t qs, bool keep_dc, int32_t* samples );

	void avc_switch_luma ( const avc_decoder& decoder, const int32_t* prediction, const int32_t* levels, int32_t qp, int32_t qs, bool switching, int32_t* out );

	void avc_switch_chroma ( const avc_decoder& decoder, const int32_t* prediction, const int32_t* dc_levels, const int32_t ac_levels [ 4 ] [ 16 ], int32_t qp, int32_t qs, bool switching, int32_t* out );
}