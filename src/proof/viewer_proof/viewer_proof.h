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

	bool text_handles_fit_the_words ( );

	bool align_uses_what_is_drawn ( );

	bool viewer_point_is ( const comp::composition& open, const char* layer, int32_t mask, int32_t index, float x, float y );

	bool viewer_masks_edit_by_hand ( );

	float viewer_gap ( const float* a, const float* b );

	bool motion_paths_and_snapping ( );
}