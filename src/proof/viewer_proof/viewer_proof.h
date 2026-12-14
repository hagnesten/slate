#pragma once

#include "draw/canvas/canvas.h"
#include "draw/surface/surface.h"
#include "comp/handles/handles.h"

namespace proof {
	bool viewer_controls_change_the_view ( );

	int32_t viewer_count_color ( const draw::canvas& frame, int32_t channel );

	bool viewer_3d_views_look_around ( );

	void viewer_frame ( draw::surface& page, float x, float y, bool down, bool pressed, bool released, bool shift, double time );

	void viewer_drag ( draw::surface& page, float x, float y, float to_x, float to_y, bool shift, double time );

	bool viewer_corner ( const comp::composition& open, const char* name, comp::handle_kind kind, float& x, float& y );

	bool viewer_handles_drag_layers ( );
}