#pragma once

#include "draw/surface/surface.h"
#include "draw/canvas/canvas.h"

namespace workbench {
	struct viewer_state {
		draw::canvas frame;
		uint64_t shown = 0;
		uint64_t stamp = 0;
		double time = -1.0;
	};

	extern viewer_state viewer_now;

	draw::rect viewer_fit ( draw::rect area, float width, float height, float margin );

	void viewer_transport ( draw::rect bar );

	void viewer_view ( draw::rect area );
}