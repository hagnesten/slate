#pragma once

#include "draw/surface/surface.h"
#include "studio/widgets/field/field.h"
#include "comp/project/project.h"

namespace workbench {
	struct marker_view_state {
		studio::field_text note;
		float scroll = 0.0f;
	};

	extern marker_view_state marker_view_now;

	void marker_view_run ( const char* action, double time, const char* text );

	void marker_view_row ( draw::rect row, int32_t index, const comp::composition& open, const comp::marker& which );

	void marker_view ( draw::rect area );
}