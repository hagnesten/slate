#pragma once

#include "draw/icons/icons.h"

namespace studio {
	constexpr float rail_width = 64.0f;

	constexpr float rail_item = 56.0f;

	int32_t rail ( uint64_t id, draw::rect area, const char* const* names, const draw::icon* icons, int32_t count, int32_t selected );
}