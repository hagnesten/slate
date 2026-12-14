#pragma once

#include "media/video/vp9/vp9.h"
#include "media/video/avi/avi.h"

namespace proof {
	void vp9_planes ( const media::vp9_decoder& from, base::list < uint8_t >& out );

	bool vp9_split ( media::film& movie, bool ivf );

	int32_t vp9_compare_stream ( media::film& movie, const base::list < uint8_t >& expected, bool digests, int32_t& frames, int32_t& first_bad );

	int32_t vp9_compare_folder ( const char* folder );

	bool vp9_sample_plays ( );

	bool vp9_tiles_decode_in_parallel ( );

	bool vp9_decodes_like_libvpx ( );
}