#pragma once

#include "media/video/vp8/vp8.h"

namespace proof {
	bool vp8_body ( const uint8_t* data, int64_t size, const uint8_t*& body, int64_t& bytes );

	void vp8_planes ( const media::vp8_picture& from, base::list < uint8_t >& out );

	int32_t vp8_compare_stream ( const base::list < uint8_t >& file, const base::list < uint8_t >& expected, int32_t& frames, int32_t& first_bad );

	int32_t vp8_compare_folder ( const char* folder );

	bool vp8_decodes_like_libwebp ( );

	bool vp8_inter_frames_decode ( );

	void webp_put32 ( base::list < uint8_t >& out, uint32_t value );

	void webp_put24 ( base::list < uint8_t >& out, uint32_t value );

	bool webp_animations_play ( );

	double vp8_round_trip ( int32_t width, int32_t height, int32_t quality );

	bool webm_renders_with_vp8 ( );
}