#pragma once

#include "draw/surface/surface.h"
#include "draw/canvas/canvas.h"
#include "comp/composition/composition.h"

namespace workbench {
	struct viewer_state {
		draw::canvas frame;
		uint64_t shown = 0;
		uint64_t stamp = 0;
		double time = -1.0;
		bool angles = false;
		bool rough = false;
	};

	extern viewer_state viewer_now;

	draw::rect viewer_fit ( draw::rect area, float width, float height, float margin );

	void viewer_transport ( draw::rect bar );

	uint64_t viewer_live_angle ( const comp::composition& open );

	void viewer_cut ( comp::composition& open, int32_t index );

	draw::rect viewer_angles ( draw::rect body, comp::composition& open );

	void viewer_view ( draw::rect area );
}