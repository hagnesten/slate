#pragma once

#include "draw/surface/surface.h"

namespace proof {
	struct motion_run {
		draw::surface page;
		draw::surface middle;
		draw::surface rest;
		int32_t width = 1440;
		int32_t height = 900;
		bool settled = false;
	};

	void motion_play ( motion_run& run, double from, int32_t frames, int32_t keep );

	void motion_rest ( motion_run& run );

	bool motion_same ( const draw::surface& a, const draw::surface& b );

	bool motion_landed ( const motion_run& run );

	bool motion_stage ( const char* script, motion_run& run, draw::surface& shut );

	bool timeline_rows_reflow_and_land ( );

	void motion_point ( motion_run& run, draw::surface& page, float x, float y, double time );

	bool tips_wait_then_fade ( );

	bool panels_fade_in_and_land ( );

	bool chosen_buttons_fade_and_land ( );

	bool inspector_pickers_reveal_and_land ( );

	bool overlays_fade_and_land ( );
}