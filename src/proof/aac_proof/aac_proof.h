#pragma once

#include "base/list/list.h"

namespace proof {
	int32_t aac_compare_folder ( const char* folder );

	bool aac_parametric_matches ( );

	bool aac_decodes_like_ffmpeg ( );
}