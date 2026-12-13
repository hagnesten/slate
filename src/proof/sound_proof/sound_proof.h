#pragma once

#include "media/sound/clip/clip.h"
#include "draw/canvas/canvas.h"

namespace proof {
	void sound_tone ( media::sound& out, int32_t rate, int32_t channels, float hertz, float seconds, float level );

	float sound_heard ( const char* name, double time, int32_t channel );

	bool wav_round_trips ( );

	bool resampling_keeps_tones ( );

	bool audio_layers_mix_into_sound ( );

	bool audio_survives_saving_and_export ( );

	bool dot_at ( const char* name, double time, int32_t x );

	bool layers_stretch_reverse_and_remap ( );

	void voice_tone ( media::sound& out, float pitch, float level );

	float voice_run ( const char* name, int32_t setting, float value, media::sound& io );

	bool more_audio_effects_shape_sound ( );

	bool insert_and_overwrite_place_clips ( );

	bool tidy_tools_arrange_and_key ( );

	bool keyframe_assistants_shape_motion ( );

	bool roving_keys_even_the_speed ( );

	bool auto_reframe_follows_the_action ( );

	bool strokes_and_spectrum_draw ( );

	float denoise_tone ( const base::list < float >& stereo, int32_t from, int32_t count, float& rest );

	bool noise_reduction_keeps_the_tone ( );

	float tone_at ( const base::list < float >& stereo, int32_t from, int32_t count, float hertz );

	bool pitch_shift_holds_steady ( );

	bool work_area_bounds_playback_and_renders ( );

	float time_sample ( const draw::canvas& from, int32_t x, int32_t channel );

	bool time_effects_reach_other_frames ( );

	bool timeline_edits_keep_cuts_closed ( );

	bool speech_and_beats_are_found ( );

	bool own_templates_save_and_return ( );

	bool every_template_builds_and_draws ( );

	bool layers_split_fit_and_precompose ( );

	bool luts_bake_apply_and_curves_bend ( );

	bool captions_and_markers_round_trip ( );

	bool tracking_follows_and_steadies ( );

	bool red_at ( const char* name, int32_t x, int32_t y );

	bool layers_have_depth_and_cameras ( );

	bool transitions_bring_layers_in_and_out ( );

	bool lights_shade_3d_layers ( );

	int32_t ink_in ( const char* name, double time, int32_t from_x, int32_t to_x );

	bool text_animates_letter_by_letter ( );

	bool shapes_trim_and_draw_on ( );

	float sound_with ( const char* name, const char* effect, double time, int32_t channel );

	bool audio_effects_shape_sound ( );
}