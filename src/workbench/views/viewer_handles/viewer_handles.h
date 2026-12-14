#pragma once

#include "comp/composition/composition.h"
#include "comp/handles/handles.h"
#include "draw/surface/surface.h"

namespace workbench {
	constexpr float viewer_handle_size = 7.0f;

	constexpr float viewer_handle_reach = 6.0f;

	constexpr float viewer_turn_reach = 18.0f;

	constexpr float viewer_snap_reach = 8.0f;

	comp::layer* viewer_selected ( comp::composition& open );

	void viewer_handles_draw ( comp::composition& open, const comp::layer& which );

	bool viewer_handles ( draw::rect stage, comp::composition& open );
}