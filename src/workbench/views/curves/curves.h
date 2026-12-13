#pragma once

#include "draw/surface/surface.h"
#include "comp/composition/composition.h"

namespace workbench {
	struct curves_state {
		int32_t channel = 0;
		int32_t dragging = -1;
		bool busy = false;
	};

	extern curves_state curves_now;

	void curves_plot ( draw::rect graph, const float* pairs, draw::color tint, float width );

	void curves_view ( draw::rect area );
}