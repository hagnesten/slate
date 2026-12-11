#pragma once

#include "draw/surface/surface.h"

namespace studio {
	float tabs_width ( const char* const* names, int32_t count );

	int32_t tabs ( uint64_t id, draw::rect area, const char* const* names, int32_t count, int32_t selected );
}