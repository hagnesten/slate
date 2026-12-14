#pragma once

#include "comp/composition/composition.h"
#include "draw/surface/surface.h"

namespace workbench {
	constexpr float viewer_ruler_size = 18.0f;

	constexpr float viewer_guide_reach = 4.0f;

	float viewer_tick_step ( float scale );

	void viewer_ruler_across ( draw::rect band, const comp::composition& open );

	void viewer_ruler_down ( draw::rect band, const comp::composition& open );

	void viewer_guides ( draw::rect stage, draw::rect across, draw::rect down );

	void viewer_grid ( const comp::composition& open );

	void viewer_thirds ( const comp::composition& open );

	void viewer_safe ( const comp::composition& open );

	void viewer_overlays ( draw::rect stage, draw::rect across, draw::rect down, const comp::composition& open );
}