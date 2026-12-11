#pragma once

#include "draw/surface/surface.h"

namespace studio {
	bool save_surface ( const draw::surface& from, const char* path );

	void capture_draw ( draw::surface& frame, int32_t width, int32_t height, double time );

	bool capture_frame ( const char* path, int32_t width, int32_t height );
}