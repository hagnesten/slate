#pragma once

#include "draw/canvas/canvas.h"

namespace proof {
	bool viewer_controls_change_the_view ( );

	int32_t viewer_count_color ( const draw::canvas& frame, int32_t channel );

	bool viewer_3d_views_look_around ( );
}