#pragma once

#include "draw/surface/surface.h"
#include "host/window/window.h"

namespace studio {
	struct session_state {
		draw::surface frame;
		host::window_input input;
		int64_t frames = 0;
		int64_t frame_limit = 0;
		bool open = false;
		bool serving = false;
		base::list < char > incoming;
		double launched = 0.0;
		double first_shown = 0.0;
		bool pacing = false;
		int32_t open_width = 1440;
		int32_t open_height = 900;
		double draw_total = 0.0;
		double show_total = 0.0;
		double draw_most = 0.0;
		double gap_total = 0.0;
		double gap_most = 0.0;
		double last_end = 0.0;
		int64_t timed = 0;
	};

	void session_pace_report ( );

	extern session_state session_now;

	host::window_zone session_zone ( draw::rect area );

	void session_draw ( );

	void session_serve ( );

	int32_t session_run ( int64_t frame_limit, bool serving );
}