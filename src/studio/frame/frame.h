#pragma once

#include "draw/surface/surface.h"
#include "studio/workspaces/workspaces.h"

namespace studio {
	enum class frame_ask : int32_t {
		NONE,
		MINIMIZE,
		MAXIMIZE,
		CLOSE
	};

	struct frame_state {
		workspace active = workspace::EDIT;
		draw::rect drag;
		frame_ask asked = frame_ask::NONE;
	};

	extern frame_state frame_now;

	extern const char* const menu_names [ 9 ];

	void frame_mark ( draw::rect area );

	frame_ask frame_keys ( draw::rect area );

	void frame_title ( draw::rect bar );

	void frame_status ( draw::rect bar );

	void frame_draw ( );
}