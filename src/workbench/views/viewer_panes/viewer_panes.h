#pragma once

#include "comp/composition/composition.h"
#include "comp/look/look.h"
#include "draw/surface/surface.h"

namespace workbench {
	constexpr float viewer_orbit_speed = 0.35f;

	draw::rect viewer_pane_rect ( draw::rect stage, int32_t layout, int32_t index );

	void viewer_pane_title ( draw::rect pane, comp::look_kind view, bool active );

	void viewer_side_frame ( comp::composition& open, int32_t index );

	void viewer_side_pane ( draw::rect pane, comp::composition& open, int32_t index );

	draw::rect viewer_panes ( draw::rect stage, comp::composition& open );

	void viewer_orbit ( draw::rect stage );
}