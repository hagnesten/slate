#pragma once

#include "base/list/list.h"

namespace proof {
	int32_t vorbis_compare_folder ( const char* folder );

	bool vorbis_lacing_splits ( );

	bool vorbis_lsp_floor_matches ( );

	bool vorbis_decodes_like_ffmpeg ( );
}