#pragma once

#include "draw/path/path.h"

namespace comp {
	float ring_area ( const draw::outline& from, int32_t first, int32_t last );

	void path_offset ( draw::outline& path, float amount );

	void path_zigzag ( draw::outline& path, float size, int32_t ridges );

	void path_twist ( draw::outline& path, float angle );

	void path_wiggle ( draw::outline& path, float size, float detail, double time, uint32_t seed );
}