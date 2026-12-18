#include "proof/runner/runner.h"
#include "proof/base_proof/base_proof.h"
#include "proof/media_proof/media_proof.h"
#include "proof/studio_proof/studio_proof.h"
#include "proof/workbench_proof/workbench_proof.h"
#include "proof/motion_proof/motion_proof.h"
#include "proof/comp_proof/comp_proof.h"
#include "proof/beat_proof/beat_proof.h"
#include "proof/draw_proof/draw_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "proof/fx_proof/fx_proof.h"
#include "proof/output_proof/output_proof.h"
#include "proof/anim_proof/anim_proof.h"
#include "proof/expression_proof/expression_proof.h"
#include "proof/debugger_proof/debugger_proof.h"
#include "proof/watch_proof/watch_proof.h"
#include "proof/sound_proof/sound_proof.h"
#include "proof/solve_proof/solve_proof.h"
#include "proof/font_proof/font_proof.h"
#include "proof/look_proof/look_proof.h"
#include "proof/grade_proof/grade_proof.h"
#include "proof/stream_proof/stream_proof.h"
#include "proof/join_proof/join_proof.h"
#include "proof/text_proof/text_proof.h"
#include "proof/angle_proof/angle_proof.h"
#include "proof/flow_proof/flow_proof.h"
#include "proof/shape_proof/shape_proof.h"
#include "proof/panel_proof/panel_proof.h"
#include "proof/bus_proof/bus_proof.h"
#include "proof/pulse_proof/pulse_proof.h"
#include "proof/preview_proof/preview_proof.h"
#include "proof/viewer_proof/viewer_proof.h"
#include "proof/docs_proof/docs_proof.h"
#include "proof/script_proof/script_proof.h"
#include "proof/python_proof/python_proof.h"
#include "proof/js_proof/js_proof.h"
#include "proof/scriptui_proof/scriptui_proof.h"
#include "proof/examples_proof/examples_proof.h"
#include "proof/scripts_proof/scripts_proof.h"
#include "proof/jit_proof/jit_proof.h"
#include "proof/plugin_proof/plugin_proof.h"
#include "proof/command_proof/command_proof.h"
#include "proof/mxf_proof/mxf_proof.h"
#include "proof/scene_proof/scene_proof.h"
#include "proof/svg_proof/svg_proof.h"
#include "proof/psd_proof/psd_proof.h"
#include "proof/exr_proof/exr_proof.h"
#include "proof/vp8_proof/vp8_proof.h"
#include "proof/vp9_proof/vp9_proof.h"
#include "proof/hevc_proof/hevc_proof.h"
#include "proof/av1_proof/av1_proof.h"
#include "proof/speech_proof/speech_proof.h"
#include "proof/node_proof/node_proof.h"
#include "proof/alsa_proof/alsa_proof.h"
#include "proof/drive_proof/drive_proof.h"
#include "proof/record_proof/record_proof.h"
#include "proof/model_proof/model_proof.h"
#include "proof/aac_encode_proof/aac_encode_proof.h"
#include "proof/dwa_proof/dwa_proof.h"
#include "proof/mp3_proof/mp3_proof.h"
#include "proof/aac_proof/aac_proof.h"
#include "proof/vorbis_proof/vorbis_proof.h"
#include "proof/opus_proof/opus_proof.h"
#include "proof/parity_proof/parity_proof.h"
#include "proof/generate_proof/generate_proof.h"
#include "proof/key_proof/key_proof.h"
#include "proof/style_proof/style_proof.h"
#include "proof/time_proof/time_proof.h"
#include "proof/world_proof/world_proof.h"
#include "proof/depth_proof/depth_proof.h"
#include "proof/sound_tool_proof/sound_tool_proof.h"
#include "proof/sphere_proof/sphere_proof.h"
#include "proof/lumetri_proof/lumetri_proof.h"
#include "host/files/files.h"
#include "host/clock/clock.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const proof::entry proof::entries [ ] = {
	{ "list_grows_and_removes", list_grows_and_removes },
	{ "sound_ring_wraps_and_pads", sound_ring_wraps_and_pads },
	{ "svg_pictures_draw_their_shapes", svg_pictures_draw_their_shapes },
	{ "gpu_matches_the_processor", gpu_matches_the_processor },
	{ "gpu_blends_match_the_processor", gpu_blends_match_the_processor },
	{ "text_copies_and_moves", text_copies_and_moves },
	{ "writer_formats_numbers", writer_formats_numbers },
	{ "strings_parse_and_convert", strings_parse_and_convert },
	{ "math_matches_known_values", math_matches_known_values },
	{ "sha_matches_known_digests", sha_matches_known_digests },
	{ "sha_constants_come_from_primes", sha_constants_come_from_primes },
	{ "memory_returns_every_block", memory_returns_every_block },
	{ "threads_cover_every_row", threads_cover_every_row },
	{ "checksums_match_published_values", checksums_match_published_values },
	{ "deflate_round_trips", deflate_round_trips },
	{ "inflate_rejects_damage", inflate_rejects_damage },
	{ "png_round_trips", png_round_trips },
	{ "gif_frames_parse_back", gif_frames_parse_back },
	{ "jpeg_round_trips", jpeg_round_trips },
	{ "jpeg_progressive_matches_baseline", jpeg_progressive_matches_baseline },
	{ "jpeg_turns_and_rejects", jpeg_turns_and_rejects },
	{ "avi_round_trips", avi_round_trips },
	{ "mov_round_trips", mov_round_trips },
	{ "h264_stream_is_well_formed", h264_stream_is_well_formed },
	{ "h264_decodes_what_it_encodes", h264_decodes_what_it_encodes },
	{ "h264_reorders_b_frames", h264_reorders_b_frames },
	{ "hardware_decoding_matches", hardware_decoding_matches },
	{ "flac_round_trips_exactly", flac_round_trips_exactly },
	{ "mkv_round_trips", mkv_round_trips },
	{ "gif_reads_back_its_frames", gif_reads_back_its_frames },
	{ "tiff_reads_its_packings", tiff_reads_its_packings },
	{ "exr_keeps_bright_values", exr_keeps_bright_values },
	{ "psd_reads_flat_pictures", psd_reads_flat_pictures },
	{ "webp_reads_lossless_pictures", webp_reads_lossless_pictures },
	{ "prores_round_trips", prores_round_trips },
	{ "vc3_round_trips", vc3_round_trips },
	{ "avc_decodes_streams", avc_decodes_streams },
	{ "fonts_load_and_rasterize", fonts_load_and_rasterize },
	{ "motion_lands_exactly", motion_lands_exactly },
	{ "motion_can_be_interrupted", motion_can_be_interrupted },
	{ "motion_levels_shorten_or_skip", motion_levels_shorten_or_skip },
	{ "theme_tones_keep_contrast", theme_tones_keep_contrast },
	{ "round_shapes_cover_whole_pixels", round_shapes_cover_whole_pixels },
	{ "spacing_audit_finds_nothing", spacing_audit_finds_nothing },
	{ "fields_edit_text", fields_edit_text },
	{ "finder_finds_and_runs", finder_finds_and_runs },
	{ "menus_run_actions", menus_run_actions },
	{ "shortcuts_reach_actions", shortcuts_reach_actions },
	{ "timecode_counts_frames", timecode_counts_frames },
	{ "bin_search_filters_names", bin_search_filters_names },
	{ "layout_cuts_stay_on_pixels", layout_cuts_stay_on_pixels },
	{ "frame_draws_the_same_twice", frame_draws_the_same_twice },
	{ "workspace_switch_lands_on_rest", workspace_switch_lands_on_rest },
	{ "clicks_change_the_workspace", clicks_change_the_workspace },
	{ "viewer_fits_inside_its_room", viewer_fits_inside_its_room },
	{ "views_edit_the_project", views_edit_the_project },
	{ "lists_scroll_with_wheel_and_bar", lists_scroll_with_wheel_and_bar },
	{ "state_changes_land_on_rest", state_changes_land_on_rest },
	{ "overlays_fade_and_land", overlays_fade_and_land },
	{ "chosen_buttons_fade_and_land", chosen_buttons_fade_and_land },
	{ "timeline_rows_reflow_and_land", timeline_rows_reflow_and_land },
	{ "inspector_pickers_reveal_and_land", inspector_pickers_reveal_and_land },
	{ "tips_wait_then_fade", tips_wait_then_fade },
	{ "panels_fade_in_and_land", panels_fade_in_and_land },
	{ "json_round_trips", json_round_trips },
	{ "json_rejects_bad_text", json_rejects_bad_text },
	{ "keyframes_interpolate", keyframes_interpolate },
	{ "eased_keys_start_and_end_slow", eased_keys_start_and_end_slow },
	{ "project_saves_and_loads", project_saves_and_loads },
	{ "actions_build_a_composition", actions_build_a_composition },
	{ "actions_report_clear_errors", actions_report_clear_errors },
	{ "undo_restores_every_step", undo_restores_every_step },
	{ "script_runs_lines", script_runs_lines },
	{ "mcp_lists_and_calls_tools", mcp_lists_and_calls_tools },
	{ "every_action_is_complete", every_action_is_complete },
	{ "blend_modes_match_their_formulas", blend_modes_match_their_formulas },
	{ "unscaled_places_stay_sharp", unscaled_places_stay_sharp },
	{ "paths_cover_the_right_area", paths_cover_the_right_area },
	{ "strokes_have_their_width", strokes_have_their_width },
	{ "shape_layers_draw_and_animate", shape_layers_draw_and_animate },
	{ "text_layers_draw_words", text_layers_draw_words },
	{ "blend_modes_change_the_frame", blend_modes_change_the_frame },
	{ "shapes_and_text_survive_saving", shapes_and_text_survive_saving },
	{ "masks_cut_layers", masks_cut_layers },
	{ "masks_feather_expand_and_animate", masks_feather_expand_and_animate },
	{ "track_mattes_cut_layers", track_mattes_cut_layers },
	{ "paths_and_strokes_draw", paths_and_strokes_draw },
	{ "compositions_nest", compositions_nest },
	{ "footage_imports_and_draws", footage_imports_and_draws },
	{ "import_dialog_waits_for_the_window", import_dialog_waits_for_the_window },
	{ "finder_completes_paths", finder_completes_paths },
	{ "effect_catalog_is_complete", effect_catalog_is_complete },
	{ "gpu_effects_match_the_processor", gpu_effects_match_the_processor },
	{ "golden_frames_agree", golden_frames_agree },
	{ "every_effect_gives_clean_pixels", every_effect_gives_clean_pixels },
	{ "simulation_effects_move", simulation_effects_move },
	{ "blur_matches_full_frame", blur_matches_full_frame },
	{ "paint_strokes_brush_clone_and_erase", paint_strokes_brush_clone_and_erase },
	{ "puppet_pins_bend_layers", puppet_pins_bend_layers },
	{ "roto_brush_follows_a_subject", roto_brush_follows_a_subject },
	{ "refine_matte_snaps_to_edges", refine_matte_snaps_to_edges },
	{ "brush_effects_blur_tile_and_paint", brush_effects_blur_tile_and_paint },
	{ "maps_push_pixels_by_layers_and_handles", maps_push_pixels_by_layers_and_handles },
	{ "object_removal_fills_from_time_and_edges", object_removal_fills_from_time_and_edges },
	{ "color_effects_do_their_math", color_effects_do_their_math },
	{ "grade_effects_do_their_math", grade_effects_do_their_math },
	{ "warps_and_patterns_work", warps_and_patterns_work },
	{ "finish_effects_work", finish_effects_work },
	{ "blur_and_shadow_spread_light", blur_and_shadow_spread_light },
	{ "distort_effects_move_pixels", distort_effects_move_pixels },
	{ "effect_actions_edit_layers", effect_actions_edit_layers },
	{ "adjustment_layers_change_what_is_below", adjustment_layers_change_what_is_below },
	{ "effect_menu_adds_from_a_submenu", effect_menu_adds_from_a_submenu },
	{ "utility_effects_do_their_jobs", utility_effects_do_their_jobs },
	{ "reveal_effects_do_their_jobs", reveal_effects_do_their_jobs },
	{ "conversion_effects_do_their_jobs", conversion_effects_do_their_jobs },
	{ "color_tool_effects_do_their_jobs", color_tool_effects_do_their_jobs },
	{ "blur_tool_effects_do_their_jobs", blur_tool_effects_do_their_jobs },
	{ "distort_tool_effects_do_their_jobs", distort_tool_effects_do_their_jobs },
	{ "text_effects_do_their_jobs", text_effects_do_their_jobs },
	{ "generate_effects_do_their_jobs", generate_effects_do_their_jobs },
	{ "key_effects_do_their_jobs", key_effects_do_their_jobs },
	{ "style_effects_do_their_jobs", style_effects_do_their_jobs },
	{ "time_effects_do_their_jobs", time_effects_do_their_jobs },
	{ "world_effects_do_their_jobs", world_effects_do_their_jobs },
	{ "depth_effects_do_their_jobs", depth_effects_do_their_jobs },
	{ "sound_tool_effects_shape_sound", sound_tool_effects_shape_sound },
	{ "vr_effects_do_their_jobs", vr_effects_do_their_jobs },
	{ "lumetri_grades_in_order", lumetri_grades_in_order },
	{ "playback_advances_and_loops", playback_advances_and_loops },
	{ "transport_shortcuts_move_the_playhead", transport_shortcuts_move_the_playhead },
	{ "frame_names_follow_the_pattern", frame_names_follow_the_pattern },
	{ "queue_writes_sequences_and_gifs", queue_writes_sequences_and_gifs },
	{ "queue_writes_h264_movies", queue_writes_h264_movies },
	{ "queue_writes_jpeg_frames", queue_writes_jpeg_frames },
	{ "queue_writes_float_frames", queue_writes_float_frames },
	{ "guides_stay_out_of_renders", guides_stay_out_of_renders },
	{ "multicam_cuts_between_cameras", multicam_cuts_between_cameras },
	{ "movies_export_and_import_back", movies_export_and_import_back },
	{ "queue_renders_while_the_interface_runs", queue_renders_while_the_interface_runs },
	{ "wav_round_trips", wav_round_trips },
	{ "resampling_keeps_tones", resampling_keeps_tones },
	{ "audio_layers_mix_into_sound", audio_layers_mix_into_sound },
	{ "audio_survives_saving_and_export", audio_survives_saving_and_export },
	{ "layers_stretch_reverse_and_remap", layers_stretch_reverse_and_remap },
	{ "more_audio_effects_shape_sound", more_audio_effects_shape_sound },
	{ "insert_and_overwrite_place_clips", insert_and_overwrite_place_clips },
	{ "tidy_tools_arrange_and_key", tidy_tools_arrange_and_key },
	{ "keyframe_assistants_shape_motion", keyframe_assistants_shape_motion },
	{ "time_effects_reach_other_frames", time_effects_reach_other_frames },
	{ "work_area_bounds_playback_and_renders", work_area_bounds_playback_and_renders },
	{ "timeline_tools_drag_clips", timeline_tools_drag_clips },
	{ "timeline_twirls_and_switches_by_hand", timeline_twirls_and_switches_by_hand },
	{ "speed_graph_handles_shape_keys", speed_graph_handles_shape_keys },
	{ "inspector_pickers_set_blend_and_matte", inspector_pickers_set_blend_and_matte },
	{ "template_controls_change_the_design", template_controls_change_the_design },
	{ "fonts_read_outlines_kerning_and_names", fonts_read_outlines_kerning_and_names },
	{ "curves_and_shapers_grade", curves_and_shapers_grade },
	{ "captions_keep_their_style", captions_keep_their_style },
	{ "color_spaces_convert_and_manage", color_spaces_convert_and_manage },
	{ "point_curves_grade_by_hand", point_curves_grade_by_hand },
	{ "queue_streams_to_disk_and_is_kept", queue_streams_to_disk_and_is_kept },
	{ "joined_clips_blend_across_the_cut", joined_clips_blend_across_the_cut },
	{ "text_selects_words_lines_and_boxes", text_selects_words_lines_and_boxes },
	{ "multicam_angles_cut_live", multicam_angles_cut_live },
	{ "pixel_motion_moves_between_frames", pixel_motion_moves_between_frames },
	{ "expressions_define_functions_and_objects", expressions_define_functions_and_objects },
	{ "inspector_edits_expressions", inspector_edits_expressions },
	{ "shapes_merge_operate_and_morph", shapes_merge_operate_and_morph },
	{ "panels_move_and_resize", panels_move_and_resize },
	{ "buses_group_pan_and_master", buses_group_pan_and_master },
	{ "mixer_faders_drag", mixer_faders_drag },
	{ "speaker_speaks_pulse", speaker_speaks_pulse },
	{ "preview_caches_frames", preview_caches_frames },
	{ "region_renders_only_inside", region_renders_only_inside },
	{ "proxies_stand_in_for_footage", proxies_stand_in_for_footage },
	{ "drafts_compose_smaller", drafts_compose_smaller },
	{ "moving_previews_adapt_and_slice", moving_previews_adapt_and_slice },
	{ "drafts_halve_footage", drafts_halve_footage },
	{ "viewer_controls_change_the_view", viewer_controls_change_the_view },
	{ "viewer_3d_views_look_around", viewer_3d_views_look_around },
	{ "viewer_handles_drag_layers", viewer_handles_drag_layers },
	{ "viewer_masks_edit_by_hand", viewer_masks_edit_by_hand },
	{ "motion_paths_and_snapping", motion_paths_and_snapping },
	{ "api_docs_match_the_program", api_docs_match_the_program },
	{ "slate_script_runs_programs", slate_script_runs_programs },
	{ "slate_script_reports_errors", slate_script_reports_errors },
	{ "slate_script_edits_the_project", slate_script_edits_the_project },
	{ "python_runs_programs", python_runs_programs },
	{ "python_runs_classes", python_runs_classes },
	{ "python_runs_generators", python_runs_generators },
	{ "python_runs_loop_else_and_unpacking", python_runs_loop_else_and_unpacking },
	{ "python_runs_async", python_runs_async },
	{ "python_handles_text", python_handles_text },
	{ "python_runs_builtins", python_runs_builtins },
	{ "python_runs_standard_modules", python_runs_standard_modules },
	{ "python_runs_math", python_runs_math },
	{ "python_runs_random", python_runs_random },
	{ "python_handles_bytes", python_handles_bytes },
	{ "python_runs_hashlib", python_runs_hashlib },
	{ "python_packs_and_encodes", python_packs_and_encodes },
	{ "python_reaches_the_system", python_reaches_the_system },
	{ "python_runs_datetime", python_runs_datetime },
	{ "python_runs_re", python_runs_re },
	{ "python_knows_unicode", python_knows_unicode },
	{ "python_subclasses_builtins", python_subclasses_builtins },
	{ "python_runs_metaclasses", python_runs_metaclasses },
	{ "python_runs_enum", python_runs_enum },
	{ "python_runs_typing_and_dataclasses", python_runs_typing_and_dataclasses },
	{ "python_runs_contextlib_io_json", python_runs_contextlib_io_json },
	{ "python_runs_small_modules", python_runs_small_modules },
	{ "python_runs_web_and_formats", python_runs_web_and_formats },
	{ "python_runs_paths_and_files", python_runs_paths_and_files },
	{ "python_runs_logging_and_diffs", python_runs_logging_and_diffs },
	{ "python_runs_core_fixes", python_runs_core_fixes },
	{ "python_runs_unicodedata", python_runs_unicodedata },
	{ "python_frees_memory_while_running", python_frees_memory_while_running },
	{ "python_reports_errors", python_reports_errors },
	{ "python_spreads_arguments", python_spreads_arguments },
	{ "python_runs_with_blocks", python_runs_with_blocks },
	{ "finally_runs_on_every_exit", finally_runs_on_every_exit },
	{ "python_runs_sets", python_runs_sets },
	{ "python_grows_big_integers", python_grows_big_integers },
	{ "floats_read_and_print_exactly", floats_read_and_print_exactly },
	{ "python_raises_its_own_exceptions", python_raises_its_own_exceptions },
	{ "javascript_runs_programs", javascript_runs_programs },
	{ "javascript_reports_errors", javascript_reports_errors },
	{ "javascript_drives_the_ae_model", javascript_drives_the_ae_model },
	{ "javascript_drives_the_whole_ae_model", javascript_drives_the_whole_ae_model },
	{ "scriptui_runs_dialogs", scriptui_runs_dialogs },
	{ "scriptui_runs_palettes_and_panels", scriptui_runs_palettes_and_panels },
	{ "javascript_runs_regular_expressions", javascript_runs_regular_expressions },
	{ "javascript_runs_maps_sets_and_patterns", javascript_runs_maps_sets_and_patterns },
	{ "javascript_keeps_dates", javascript_keeps_dates },
	{ "javascript_runs_generators", javascript_runs_generators },
	{ "javascript_runs_async", javascript_runs_async },
	{ "javascript_runs_symbols_and_private_members", javascript_runs_symbols_and_private_members },
	{ "javascript_runs_the_standard_library", javascript_runs_the_standard_library },
	{ "javascript_counts_utf16_units", javascript_counts_utf16_units },
	{ "javascript_formats_with_intl", javascript_formats_with_intl },
	{ "javascript_runs_proxies", javascript_runs_proxies },
	{ "scripting_examples_match", scripting_examples_match },
	{ "code_editor_edits_text", code_editor_edits_text },
	{ "jit_matches_the_interpreter", jit_matches_the_interpreter },
	{ "scripts_panel_runs_scripts", scripts_panel_runs_scripts },
	{ "languages_build_the_same_project", languages_build_the_same_project },
	{ "speed_budget_composition", speed_budget_composition },
	{ "speed_budget_gpu_preview", speed_budget_gpu_preview },
	{ "speed_budget_scrub", speed_budget_scrub },
	{ "webm_renders_with_vp8", webm_renders_with_vp8 },
	{ "exports_set_resolution_and_rate", exports_set_resolution_and_rate },
	{ "renders_run_in_another_process", renders_run_in_another_process },
	{ "renders_split_across_processes", renders_split_across_processes },
	{ "renders_pause_resume_and_cancel", renders_pause_resume_and_cancel },
	{ "renders_finish_without_a_window", renders_finish_without_a_window },
	{ "background_renders_carry_settings", background_renders_carry_settings },
	{ "split_renders_cover_formats", split_renders_cover_formats },
	{ "scenes_found_in_a_movie", scenes_found_in_a_movie },
	{ "auto_orient_follows_the_path", auto_orient_follows_the_path },
	{ "expression_controls_feed_expressions", expression_controls_feed_expressions },
	{ "channel_effects_do_their_math", channel_effects_do_their_math },
	{ "noise_effects_behave", noise_effects_behave },
	{ "mxf_round_trips", mxf_round_trips },
	{ "scenes_sort_shadow_focus_and_extrude", scenes_sort_shadow_focus_and_extrude },
	{ "svg_paints_gradients_clips_dashes_and_text", svg_paints_gradients_clips_dashes_and_text },
	{ "psd_layers_become_a_composition", psd_layers_become_a_composition },
	{ "exr_reads_pxr24_b44_and_tiles", exr_reads_pxr24_b44_and_tiles },
	{ "vp8_decodes_like_libwebp", vp8_decodes_like_libwebp },
	{ "vp8_inter_frames_decode", vp8_inter_frames_decode },
	{ "vp9_decodes_like_libvpx", vp9_decodes_like_libvpx },
	{ "vp9_tiles_decode_in_parallel", vp9_tiles_decode_in_parallel },
	{ "hevc_decodes_like_ffmpeg", hevc_decodes_like_ffmpeg },
	{ "av1_decodes_like_dav1d", av1_decodes_like_dav1d },
	{ "speech_parts_behave", speech_parts_behave },
	{ "node_view_links_a_composition", node_view_links_a_composition },
	{ "alsa_plays_through_a_loopback", alsa_plays_through_a_loopback },
	{ "properties_follow_sound_and_data", properties_follow_sound_and_data },
	{ "renders_repeat_byte_for_byte", renders_repeat_byte_for_byte },
	{ "speed_budget_export", speed_budget_export },
	{ "speed_budget_export_large", speed_budget_export_large },
	{ "undo_survives_saving", undo_survives_saving },
	{ "screen_records_into_footage", screen_records_into_footage },
	{ "models_load_and_draw_in_depth", models_load_and_draw_in_depth },
	{ "models_take_textures_and_cast_shadows", models_take_textures_and_cast_shadows },
	{ "speech_transcribes_like_whisper", speech_transcribes_like_whisper },
	{ "aac_encodes_and_decodes", aac_encodes_and_decodes },
	{ "webp_animations_play", webp_animations_play },
	{ "exr_reads_dwa_like_openexr", exr_reads_dwa_like_openexr },
	{ "mp3_decodes_like_ffmpeg", mp3_decodes_like_ffmpeg },
	{ "aac_decodes_like_ffmpeg", aac_decodes_like_ffmpeg },
	{ "vorbis_decodes_like_ffmpeg", vorbis_decodes_like_ffmpeg },
	{ "opus_decodes_like_libopus", opus_decodes_like_libopus },
	{ "masks_morph_feather_and_flip", masks_morph_feather_and_flip },
	{ "roving_keys_even_the_speed", roving_keys_even_the_speed },
	{ "auto_reframe_follows_the_action", auto_reframe_follows_the_action },
	{ "strokes_and_spectrum_draw", strokes_and_spectrum_draw },
	{ "noise_reduction_keeps_the_tone", noise_reduction_keeps_the_tone },
	{ "pitch_shift_holds_steady", pitch_shift_holds_steady },
	{ "camera_solver_recovers_a_known_move", camera_solver_recovers_a_known_move },
	{ "camera_track_solves_a_rendered_scene", camera_track_solves_a_rendered_scene },
	{ "plane_track_follows_a_card", plane_track_follows_a_card },
	{ "two_point_track_steadies_a_turn", two_point_track_steadies_a_turn },
	{ "warp_stabilizer_calms_shake", warp_stabilizer_calms_shake },
	{ "timeline_edits_keep_cuts_closed", timeline_edits_keep_cuts_closed },
	{ "speech_and_beats_are_found", speech_and_beats_are_found },
	{ "own_templates_save_and_return", own_templates_save_and_return },
	{ "every_template_builds_and_draws", every_template_builds_and_draws },
	{ "layers_split_fit_and_precompose", layers_split_fit_and_precompose },
	{ "luts_bake_apply_and_curves_bend", luts_bake_apply_and_curves_bend },
	{ "captions_and_markers_round_trip", captions_and_markers_round_trip },
	{ "tracking_follows_and_steadies", tracking_follows_and_steadies },
	{ "layers_have_depth_and_cameras", layers_have_depth_and_cameras },
	{ "transitions_bring_layers_in_and_out", transitions_bring_layers_in_and_out },
	{ "lights_shade_3d_layers", lights_shade_3d_layers },
	{ "audio_effects_shape_sound", audio_effects_shape_sound },
	{ "text_animates_letter_by_letter", text_animates_letter_by_letter },
	{ "shapes_trim_and_draw_on", shapes_trim_and_draw_on },
	{ "help_panel_lists_and_runs_actions", help_panel_lists_and_runs_actions },
	{ "watch_off_runs_calls_at_once", watch_off_runs_calls_at_once },
	{ "watch_shows_each_step_in_order", watch_shows_each_step_in_order },
	{ "watch_pace_pause_and_stop", watch_pace_pause_and_stop },
	{ "watch_follows_and_narrates", watch_follows_and_narrates },
	{ "watch_controls_belong_to_the_person", watch_controls_belong_to_the_person },
	{ "shelves_add_effects_and_templates", shelves_add_effects_and_templates },
	{ "scopes_and_mixer_read_the_frame", scopes_and_mixer_read_the_frame },
	{ "scopes_show_parade_and_vectors", scopes_show_parade_and_vectors },
	{ "character_panel_sets_type", character_panel_sets_type },
	{ "deliver_panel_sets_output", deliver_panel_sets_output },
	{ "template_thumbnails_leave_the_project_alone", template_thumbnails_leave_the_project_alone },
	{ "graph_editor_drags_keys", graph_editor_drags_keys },
	{ "expressions_parse_and_reject", expressions_parse_and_reject },
	{ "expressions_do_arithmetic", expressions_do_arithmetic },
	{ "expressions_know_the_vocabulary", expressions_know_the_vocabulary },
	{ "expressions_format_text", expressions_format_text },
	{ "expression_errors_are_listed", expression_errors_are_listed },
	{ "expression_pick_whip_links", expression_pick_whip_links },
	{ "expressions_link_layers", expressions_link_layers },
	{ "expressions_loop_and_wiggle", expressions_loop_and_wiggle },
	{ "expressions_drive_the_frame", expressions_drive_the_frame },
	{ "expression_actions_check_first", expression_actions_check_first },
	{ "expressions_run_full_javascript", expressions_run_full_javascript },
	{ "expressions_collect_their_memory", expressions_collect_their_memory },
	{ "expression_language_menu_works", expression_language_menu_works },
	{ "expressions_know_every_method", expressions_know_every_method },
	{ "expressions_style_text", expressions_style_text },
	{ "expression_error_bar_steps", expression_error_bar_steps },
	{ "scripts_debug_and_step", scripts_debug_and_step },
	{ "scripts_debug_python_and_stop", scripts_debug_python_and_stop },
	{ "scripts_folders_run_at_startup", scripts_folders_run_at_startup },
	{ "frames_composite_in_linear_light", frames_composite_in_linear_light },
	{ "transforms_and_parents_place_layers", transforms_and_parents_place_layers },
	{ "render_tool_returns_a_picture", render_tool_returns_a_picture },
	{ "cuts_land_on_their_frames", cuts_land_on_their_frames },
	{ "transparent_pictures_keep_clean_edges", transparent_pictures_keep_clean_edges },
	{ "layer_switches_change_the_picture", layer_switches_change_the_picture },
	{ "failed_lines_stop_safely", failed_lines_stop_safely },
	{ "beat_grid_reads_known_tempos", beat_grid_reads_known_tempos },
	{ "beat_tools_cut_snap_and_keep", beat_tools_cut_snap_and_keep },
	{ "plugins_build_load_and_render", plugins_build_load_and_render },
	{ "script_plugins_run_and_reload", script_plugins_run_and_reload },
	{ "plugin_commands_run_unload_and_reload", plugin_commands_run_unload_and_reload },
	{ "info_panel_reads_the_picture", info_panel_reads_the_picture },
	{ "text_handles_fit_the_words", text_handles_fit_the_words },
	{ "align_uses_what_is_drawn", align_uses_what_is_drawn },
	{ "marker_and_align_panels_work_by_hand", marker_and_align_panels_work_by_hand },
	{ "effect_controls_work_by_hand", effect_controls_work_by_hand },
	{ "tracker_panel_tracks_by_hand", tracker_panel_tracks_by_hand },
	{ "effect_presets_work_by_hand", effect_presets_work_by_hand },
	{ "paragraphs_justify_indent_and_space", paragraphs_justify_indent_and_space },
	{ "paint_panel_paints_by_hand", paint_panel_paints_by_hand },
	{ "shortcuts_change_save_and_fire", shortcuts_change_save_and_fire },
	{ "tools_bar_works_by_hand", tools_bar_works_by_hand }
};

const int32_t proof::entry_count = static_cast < int32_t > ( sizeof ( entries ) / sizeof ( entries [ 0 ] ) );

int32_t proof::run_all ( const char* only ) {
	int32_t ran = 0;
	int32_t failed = 0;
	double began = host::seconds_now ( );

	for ( int32_t i = 0; i < entry_count; i++ ) {
		if ( only && base::find ( entries [ i ].name, only ) < 0 )
			continue;

		base::writer line;
		bool passed = entries [ i ].run ( );

		ran++;

		if ( !passed )
			failed++;

		host::print ( line.add ( passed ? "ok    " : "FAIL  " ).add ( entries [ i ].name ).add ( "\n" ).get ( ) );
	}

	base::writer total;

	total.number ( ran - failed ).add ( " of " ).number ( ran ).add ( " passed in " ).fixed ( host::seconds_now ( ) - began, 2 ).add ( " s\n" );
	host::print ( total.get ( ) );

	return failed;
}