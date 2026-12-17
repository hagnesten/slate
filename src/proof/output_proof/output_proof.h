#pragma once

#include "base/types/types.h"
#include "output/queue/queue.h"

namespace proof {
	bool playback_advances_and_loops ( );

	bool transport_shortcuts_move_the_playhead ( );

	bool frame_names_follow_the_pattern ( );

	bool queue_writes_sequences_and_gifs ( );

	bool exports_set_resolution_and_rate ( );

	bool renders_run_in_another_process ( );

	bool renders_split_across_processes ( );

	int32_t part_files ( const output::job& which );

	bool handoff_until ( double seconds, int32_t job, int32_t finished_parts );

	bool renders_pause_resume_and_cancel ( );

	bool renders_finish_without_a_window ( );

	bool background_renders_carry_settings ( );

	bool split_renders_cover_formats ( );

	bool scenes_found_in_a_movie ( );

	bool queue_writes_h264_movies ( );

	bool queue_writes_jpeg_frames ( );

	bool queue_writes_float_frames ( );

	bool guides_stay_out_of_renders ( );

	bool multicam_cuts_between_cameras ( );

	bool movies_export_and_import_back ( );

	bool queue_renders_while_the_interface_runs ( );

	bool help_panel_lists_and_runs_actions ( );

	bool renders_repeat_byte_for_byte ( );

	constexpr double export_budget = 33.3;

	constexpr double export_large_budget = 166.6;

	constexpr int32_t budget_warm = 3;

	void budget_scene ( base::writer& script, int32_t scale, int32_t rate );

	double budget_render ( );

	bool speed_budget_export_large ( );

	bool speed_budget_export ( );
}