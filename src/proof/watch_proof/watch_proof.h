#pragma once

#include "draw/surface/surface.h"

namespace proof {
	void watch_call ( int32_t id, const char* name, const char* arguments );

	void watch_frames ( draw::surface& page, double from, double to );

	bool watch_off_runs_calls_at_once ( );

	bool watch_shows_each_step_in_order ( );

	bool watch_pace_pause_and_stop ( );

	bool watch_follows_and_narrates ( );

	bool watch_controls_belong_to_the_person ( );

	bool shelves_add_effects_and_templates ( );

	bool scopes_and_mixer_read_the_frame ( );

	bool scopes_show_parade_and_vectors ( );

	bool character_panel_sets_type ( );

	bool deliver_panel_sets_output ( );

	bool template_thumbnails_leave_the_project_alone ( );

	bool graph_editor_drags_keys ( );
}