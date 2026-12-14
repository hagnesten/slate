#pragma once

#include "draw/surface/surface.h"
#include "host/window/window.h"

namespace studio {
	constexpr int32_t pace_phases = 6;

	constexpr int32_t pace_length = 60;

	constexpr int32_t pace_warmup = 120;

	struct pace_phase {
		double draw_total = 0.0;
		double draw_most = 0.0;
		double gap_total = 0.0;
		double gap_most = 0.0;
		int32_t frames = 0;
		int32_t missed = 0;
		int32_t worst_step = -1;
	};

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
		double show_total = 0.0;
		double last_end = 0.0;
		pace_phase phases [ pace_phases ];
		int32_t pace_width = 0;
		int32_t pace_height = 0;
	};

	int32_t session_pace_phase ( int64_t frame );

	void session_pace_drive ( );

	bool session_pace_report ( );

	extern session_state session_now;

	host::window_zone session_zone ( draw::rect area );

	void session_draw ( );

	void session_serve ( );

	int32_t session_run ( int64_t frame_limit, bool serving );
}