#pragma once

#include "media/video/av1/av1_state/av1_state.h"

namespace proof {
	void av1_dump ( const media::av1_frame& frame );

	int32_t av1_compare_file ( const char* stream, const char* digests, int32_t& frames, int32_t& first_bad );

	int32_t av1_compare_folder ( const char* folder, const char* only );

	bool av1_sample_plays ( );

	bool av1_decodes_like_dav1d ( );
}