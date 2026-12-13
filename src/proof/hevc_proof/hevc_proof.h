#pragma once

#include "media/video/hevc/hevc_state/hevc_state.h"

namespace proof {
	int32_t hevc_hex ( char letter );

	void hevc_dump ( const media::hevc_picture& picture );

	int32_t hevc_read_digests ( const base::list < uint8_t >& text, base::list < uint8_t >& digests );

	int32_t hevc_compare_file ( const char* stream, const char* digests, int32_t& frames, int32_t& first_bad );

	int32_t hevc_compare_folder ( const char* folder, const char* only );

	bool hevc_sample_plays ( );

	bool hevc_decodes_like_ffmpeg ( );
}