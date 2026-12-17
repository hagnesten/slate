#pragma once

#include "draw/surface/surface.h"
#include "draw/icons/icons.h"
#include "comp/composition/composition.h"
#include "base/json/json.h"

namespace workbench {
	struct viewer_tools_state {
		bool ellipse = false;
		bool dragging = false;
		float from_x = 0.0f;
		float from_y = 0.0f;
		float to_x = 0.0f;
		float to_y = 0.0f;
		float pan_x = 0.0f;
		float pan_y = 0.0f;
		int32_t pin = -1;
	};

	struct viewer_tool_button {
		const char* label = "";
		const char* name = "";
		int32_t tool = 0;
		int32_t paint = -1;
		bool ellipse = false;
		draw::icon mark = draw::icon::NONE;
	};

	constexpr int32_t viewer_tool_button_count = 13;

	extern const viewer_tool_button viewer_tool_buttons [ viewer_tool_button_count ];

	extern viewer_tools_state viewer_tools_now;

	bool viewer_tool_lit ( const viewer_tool_button& which );

	bool viewer_tool_choose ( const char* name );

	constexpr float viewer_tools_height = 32.0f;

	bool viewer_tools_named ( float width );

	int32_t viewer_tools_rows ( float width );

	void viewer_tools_bar ( draw::rect area );

	void viewer_tools_add ( const char* action, base::json& args, const char* layer, float x, float y );

	void viewer_tools_hand ( draw::rect stage, comp::composition& open );

	void viewer_tools_zoom ( draw::rect stage, comp::composition& open, float margin );

	void viewer_tools_shape ( draw::rect canvas, comp::composition& open );

	void viewer_tools_type ( draw::rect canvas, comp::composition& open );

	void viewer_tools_puppet ( draw::rect canvas, comp::composition& open );

	void viewer_tools_use ( draw::rect stage, draw::rect canvas, comp::composition& open, float margin );

	void viewer_tools_preview ( const comp::composition& open );
}