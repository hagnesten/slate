#pragma once

#include "draw/surface/surface.h"
#include "host/window/window.h"

namespace proof {
	bool motion_lands_exactly ( );

	bool motion_can_be_interrupted ( );

	bool motion_levels_shorten_or_skip ( );

	bool theme_tones_keep_contrast ( );

	bool round_shapes_cover_whole_pixels ( );

	bool spacing_audit_finds_nothing ( );

	void key_frame ( draw::surface& page, host::key code, uint32_t letter, bool ctrl, bool shift, double time );

	bool fields_edit_text ( );

	bool finder_finds_and_runs ( );

	bool menus_run_actions ( );

	bool shortcuts_reach_actions ( );

	bool info_panel_reads_the_picture ( );

	bool shortcuts_change_save_and_fire ( );
}