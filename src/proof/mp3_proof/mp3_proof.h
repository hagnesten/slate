#pragma once

#include "base/list/list.h"

namespace proof {
	int32_t mp3_compare_folder ( const char* folder );

	bool mp3_decodes_like_ffmpeg ( );
}