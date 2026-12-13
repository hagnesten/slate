#pragma once

#include "base/list/list.h"

namespace proof {
	void aac_test_signal ( base::list < float >& out, int32_t rate, int32_t channels, int32_t frames );

	double aac_round_trip ( int32_t rate, int32_t channels, int32_t bitrate, int32_t& short_blocks, int32_t& packets );

	double aac_transform_trip ( bool shorts );

	bool mp4_carries_aac ( );

	bool aac_encodes_and_decodes ( );
}