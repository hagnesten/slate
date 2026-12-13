#pragma once

#include "media/video/hevc/hevc_state/hevc_state.h"

namespace media {
	int32_t hevc_ceil_log2 ( int32_t value );

	int32_t hevc_profile ( base::bits_in& from, int32_t sub_layers );

	void hevc_default_scaling ( hevc_scaling& into );

	bool hevc_scaling_data ( base::bits_in& from, hevc_scaling& into );

	bool hevc_short_rps ( base::bits_in& from, const hevc_rps* sets, int32_t index, int32_t count, hevc_rps& into );

	void hevc_sub_layer_hrd ( base::bits_in& from, int32_t count, bool sub_pic );

	void hevc_hrd ( base::bits_in& from, bool common, int32_t sub_layers );

	void hevc_vui ( base::bits_in& from, hevc_sps& into );

	bool hevc_parse_sps ( hevc_decoder& decoder, base::bits_in& from );

	bool hevc_parse_pps ( hevc_decoder& decoder, base::bits_in& from );

	bool hevc_activate ( hevc_decoder& decoder );
}