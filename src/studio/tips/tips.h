#pragma once

#include "draw/surface/surface.h"
#include "base/text/text.h"

namespace studio {
	constexpr double tips_wait = 0.5;

	constexpr double tips_warm = 0.4;

	struct tips_state {
		uint64_t over = 0;
		uint64_t found = 0;
		uint64_t passed = 0;
		draw::rect found_area;
		base::text found_text;
		draw::rect area;
		base::text text;
		double since = 0.0;
		double last_shown = -10.0;
	};

	extern tips_state tips_now;

	void tip ( uint64_t id, draw::rect area, const char* text );

	void tips_draw ( draw::rect window );
}