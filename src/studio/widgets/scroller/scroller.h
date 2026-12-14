#pragma once

#include "draw/surface/surface.h"

namespace studio {
	enum class scroll_way : int32_t {
		DOWN,
		ACROSS
	};

	constexpr float scroll_thick = 8.0f;

	constexpr float scroll_step = 56.0f;

	float scroll_wheel ( draw::rect area, scroll_way way );

	float scroll_bar ( uint64_t id, draw::rect view, float content, float& offset, scroll_way way );
}