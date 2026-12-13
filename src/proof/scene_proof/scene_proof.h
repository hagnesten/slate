#pragma once

#include "draw/canvas/canvas.h"

namespace proof {
	float scene_bright ( const draw::canvas& frame );

	int32_t scene_soft ( const draw::canvas& frame, float low, float high );

	bool scene_frame ( const char* script, double time, draw::canvas& out );

	bool scenes_sort_shadow_focus_and_extrude ( );
}