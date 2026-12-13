#pragma once

#include "draw/surface/surface.h"
#include "comp/composition/composition.h"

namespace workbench {
	constexpr float mixer_low = -60.0f;

	constexpr float mixer_high = 12.0f;

	struct mixer_state {
		uint64_t drag = 0;
		bool marked = false;
		float scroll = 0.0f;
		bool overflow = false;
	};

	extern mixer_state mixer_now;

	void mixer_meter ( draw::rect bar, float level );

	float mixer_place ( float decibels );

	bool mixer_fader ( uint64_t id, draw::rect track, float decibels, float& out );

	void mixer_route ( comp::composition& open, comp::layer& each );

	void mixer_output ( comp::composition& open, draw::rect& body );

	void mixer_buses ( comp::composition& open, draw::rect& body );

	void mixer_layers ( comp::composition& open, draw::rect& body );

	void mixer_view ( draw::rect area );
}