#pragma once

#include "comp/composition/composition.h"
#include "draw/surface/surface.h"

namespace workbench {
	enum class timeline_tool : int32_t {
		SELECT,
		RIPPLE,
		ROLL,
		SLIP,
		SLIDE,
		COUNT
	};

	struct timeline_tools_state {
		timeline_tool tool = timeline_tool::SELECT;
		uint64_t dragging = 0;
		int32_t part = 0;
		double grab = 0.0;
		double applied = 0.0;
	};

	extern timeline_tools_state timeline_tools_now;

	extern const char* const timeline_tool_names [ static_cast < int32_t > ( timeline_tool::COUNT ) ];

	bool timeline_tool_from ( const char* name, timeline_tool& out );

	void timeline_tools_bar ( draw::rect area );

	bool timeline_tools_call ( const char* name, const comp::layer& on, const char* side, double by, double at );

	bool timeline_tools_drag ( comp::composition& in, comp::layer& each, draw::rect bar, draw::rect lane, float pixels_per_second );
}