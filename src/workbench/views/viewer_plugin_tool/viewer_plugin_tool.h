#pragma once

#include "draw/surface/surface.h"
#include "comp/project/project.h"

namespace workbench {
	struct viewer_plugin_tool_state {
		bool dragging = false;
		float start_x = 0.0f;
		float start_y = 0.0f;
		float last_x = 0.0f;
		float last_y = 0.0f;
		base::text message;
	};

	extern viewer_plugin_tool_state viewer_plugin_tool_now;

	void viewer_plugin_tool_send ( int32_t index, int32_t step, float x, float y, const comp::composition& open );

	void viewer_plugin_tool ( draw::rect canvas, comp::composition& open );
}