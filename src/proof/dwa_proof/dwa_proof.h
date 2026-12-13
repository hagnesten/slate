#pragma once

#include "base/list/list.h"

namespace proof {
	int32_t dwa_compare_folder ( const char* folder );

	bool dwa_matches ( const uint8_t* data, int32_t size, const uint8_t* pixels );

	bool exr_reads_dwa_like_openexr ( );
}