#pragma once

#include "media/images/webp/webp.h"
#include "media/video/avi/avi.h"

namespace media {
	uint32_t webp_u24 ( const uint8_t* at );

	bool webp_animated ( const uint8_t* data, int64_t size );

	bool webp_movie_read ( const uint8_t* data, int64_t size, film& out );
}