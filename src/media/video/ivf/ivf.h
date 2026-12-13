#pragma once

#include "media/video/avi/avi.h"

namespace media {
	bool ivf_is ( const uint8_t* data, int64_t size );

	bool ivf_read ( film& into );
}