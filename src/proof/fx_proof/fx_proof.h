#pragma once

#include "draw/canvas/canvas.h"
#include "draw/path/path.h"
#include "media/color/cube/cube.h"

namespace proof {
	extern media::lut proof_look;

	const media::lut* proof_look_find ( uint64_t id );

	extern draw::canvas proof_frames;

	bool proof_moment ( const void* from, double time, draw::canvas& out );

	bool proof_layer ( const void* from, int32_t index, double time, draw::canvas& out );

	bool proof_mask ( const void* from, int32_t index, double time, draw::outline& out );

	bool proof_sound ( const void* from, double start, double end, base::list < float >& out );

	bool proof_words ( const void* from, int32_t id, double time, char* out, int32_t room );

	extern float proof_settings [ 8 ] [ 4 ];

	bool proof_setting ( const void* from, int32_t setting, double time, float* out );

	void fx_picture ( draw::canvas& out );

	bool fx_run ( const char* name, draw::canvas& picture, const char* setting = nullptr, float value = 0.0f, double time = 0.5 );

	float fx_alpha_total ( const draw::canvas& from );

	bool simulation_effects_move ( );

	void blur_reference ( draw::canvas& picture, int32_t reach );

	bool blur_matches_full_frame ( );

	bool paint_strokes_brush_clone_and_erase ( );

	float pixel_channel ( const draw::canvas& from, int32_t x, int32_t y, int32_t channel );

	bool puppet_pins_bend_layers ( );

	bool roto_brush_follows_a_subject ( );

	bool refine_matte_snaps_to_edges ( );

	float fx_ripple ( const draw::canvas& from, int32_t left, int32_t right, int32_t row );

	bool brush_effects_blur_tile_and_paint ( );

	bool maps_push_pixels_by_layers_and_handles ( );

	bool object_removal_fills_from_time_and_edges ( );

	bool effect_catalog_is_complete ( );

	bool gpu_effects_match_the_processor ( );

	bool golden_picked ( const char* list, const char* name );

	bool golden_frames_agree ( );

	bool every_effect_gives_clean_pixels ( );

	bool color_effects_do_their_math ( );

	bool grade_effects_do_their_math ( );

	bool channel_effects_do_their_math ( );

	bool noise_effects_behave ( );

	bool warps_and_patterns_work ( );

	bool finish_effects_work ( );

	bool blur_and_shadow_spread_light ( );

	bool distort_effects_move_pixels ( );

	bool effect_actions_edit_layers ( );

	bool adjustment_layers_change_what_is_below ( );

	bool effect_menu_adds_from_a_submenu ( );

	void fx_two_colors ( draw::canvas& out, const float* left, const float* right );

	bool utility_effects_do_their_jobs ( );

	bool fx_wipe_ends ( const char* name, const draw::canvas& plain );

	bool reveal_effects_do_their_jobs ( );
}