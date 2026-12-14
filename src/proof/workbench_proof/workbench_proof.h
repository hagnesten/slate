#pragma once

#include "draw/surface/surface.h"
#include "comp/composition/composition.h"

namespace proof {
	bool timecode_counts_frames ( );

	bool bin_search_filters_names ( );

	bool layout_cuts_stay_on_pixels ( );

	bool frame_draws_the_same_twice ( );

	bool workspace_switch_lands_on_rest ( );

	bool clicks_change_the_workspace ( );

	bool viewer_fits_inside_its_room ( );

	void pointer_frame ( draw::surface& page, float x, float y, bool down, bool pressed, bool released, double time );

	void pointer_click ( draw::surface& page, float x, float y, double time );

	bool views_edit_the_project ( );

	bool state_changes_land_on_rest ( );

	void pointer_drag ( draw::surface& page, float x, float y, float to_x, double time );

	bool timeline_tools_drag_clips ( );

	draw::rect timeline_row_of ( uint64_t layer );

	bool timeline_twirls_and_switches_by_hand ( );

	bool speed_graph_handles_shape_keys ( );

	bool pick_spot ( uint64_t id, draw::rect& out );

	bool inspector_pickers_set_blend_and_matte ( );

	bool template_controls_change_the_design ( );

	void type_text ( draw::surface& page, const char* text, double time );

	bool inspector_edits_expressions ( );

	bool masks_morph_feather_and_flip ( );

	void pointer_wheel ( draw::surface& page, float x, float y, float wheel, float across, bool ctrl, bool shift, double time );

	bool lists_scroll_with_wheel_and_bar ( );

	bool panel_click ( draw::surface& page, uint64_t id, double time );

	bool marker_and_align_panels_work_by_hand ( );

	bool effect_controls_work_by_hand ( );

	bool tracker_panel_tracks_by_hand ( );

	bool panel_drop ( draw::surface& page, uint64_t from, float to_x, float to_y, double time );

	bool effect_presets_work_by_hand ( );

	void outline_reach ( const comp::composition& in, const char* name, float* box );

	bool paragraphs_justify_indent_and_space ( );

	bool paint_drag ( draw::surface& page, float from_x, float from_y, float to_x, float to_y, double time );

	bool paint_panel_paints_by_hand ( );

	bool canvas_drag ( draw::surface& page, float from_x, float from_y, float to_x, float to_y, double time );

	bool tools_bar_works_by_hand ( );
}