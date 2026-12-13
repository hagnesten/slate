#pragma once

#include "media/video/vp8/vp8.h"

namespace proof {
	bool vp8_body ( const uint8_t* data, int64_t size, const uint8_t*& body, int64_t& bytes );

	void vp8_planes ( const media::vp8_picture& from, base::list < uint8_t >& out );

	int32_t vp8_compare_folder ( const char* folder );

	bool vp8_decodes_like_libwebp ( );

	void webp_put32 ( base::list < uint8_t >& out, uint32_t value );

	void webp_put24 ( base::list < uint8_t >& out, uint32_t value );

	bool webp_animations_play ( );
}