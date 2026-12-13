#pragma once

#include "media/video/hevc/hevc_state/hevc_state.h"

namespace media {
	int32_t hevc_total_current ( const hevc_slice& slice );

	bool hevc_weight_table ( base::bits_in& from, const hevc_sps& sps, hevc_slice& slice );

	bool hevc_slice_header ( hevc_decoder& decoder, base::bits_in& from );
}