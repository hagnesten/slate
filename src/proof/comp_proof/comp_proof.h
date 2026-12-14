#pragma once

#include "base/types/types.h"
#include "draw/canvas/canvas.h"

namespace proof {
	bool json_round_trips ( );

	bool undo_survives_saving ( );

	bool json_rejects_bad_text ( );

	bool keyframes_interpolate ( );

	bool eased_keys_start_and_end_slow ( );

	bool project_saves_and_loads ( );

	bool actions_build_a_composition ( );

	bool actions_report_clear_errors ( );

	bool undo_restores_every_step ( );

	bool script_runs_lines ( );

	bool mcp_lists_and_calls_tools ( );

	bool every_action_is_complete ( );

	bool frames_composite_in_linear_light ( );

	bool transforms_and_parents_place_layers ( );

	bool render_tool_returns_a_picture ( );

	bool cuts_land_on_their_frames ( );

	bool transparent_pictures_keep_clean_edges ( );

	int32_t soft_pixels ( const draw::canvas& frame );

	bool layer_switches_change_the_picture ( );

	bool failed_lines_stop_safely ( );
}