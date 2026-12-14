#pragma once

#include "base/list/list.h"
#include "base/bits/bits.h"
#include "media/video/av1/av1_symbol/av1_symbol.h"

namespace media {
	constexpr int32_t av1_slots = 8;

	constexpr int32_t av1_pool_size = 12;

	constexpr int32_t av1_intra_frame = 0;

	constexpr int32_t av1_last = 1;

	constexpr int32_t av1_golden = 4;

	constexpr int32_t av1_bwdref = 5;

	constexpr int32_t av1_altref2 = 6;

	constexpr int32_t av1_altref = 7;

	constexpr int32_t av1_key_frame = 0;

	constexpr int32_t av1_inter_frame = 1;

	constexpr int32_t av1_intra_only = 2;

	constexpr int32_t av1_switch_frame = 3;

	constexpr int32_t av1_identity = 0;

	constexpr int32_t av1_translation = 1;

	constexpr int32_t av1_rotzoom = 2;

	constexpr int32_t av1_affine = 3;

	constexpr int32_t av1_warp_bits = 16;

	constexpr uint8_t av1_block_wide [ 22 ] = { 4, 4, 8, 8, 8, 16, 16, 16, 32, 32, 32, 64, 64, 64, 128, 128, 4, 16, 8, 32, 16, 64 };

	constexpr uint8_t av1_block_high [ 22 ] = { 4, 8, 4, 8, 16, 8, 16, 32, 16, 32, 64, 32, 64, 128, 64, 128, 16, 4, 32, 8, 64, 16 };

	constexpr uint8_t av1_wide_log2 [ 22 ] = { 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 0, 2, 1, 3, 2, 4 };

	constexpr uint8_t av1_high_log2 [ 22 ] = { 0, 1, 0, 1, 2, 1, 2, 3, 2, 3, 4, 3, 4, 5, 4, 5, 2, 0, 3, 1, 4, 2 };

	constexpr uint8_t av1_tx_wide [ 19 ] = { 4, 8, 16, 32, 64, 4, 8, 8, 16, 16, 32, 32, 64, 4, 16, 8, 32, 16, 64 };

	constexpr uint8_t av1_tx_high [ 19 ] = { 4, 8, 16, 32, 64, 8, 4, 16, 8, 32, 16, 64, 32, 16, 4, 32, 8, 64, 16 };

	constexpr uint8_t av1_tx_wide_log2 [ 19 ] = { 2, 3, 4, 5, 6, 2, 3, 3, 4, 4, 5, 5, 6, 2, 4, 3, 5, 4, 6 };

	constexpr uint8_t av1_tx_high_log2 [ 19 ] = { 2, 3, 4, 5, 6, 3, 2, 4, 3, 5, 4, 6, 5, 4, 2, 5, 3, 6, 4 };

	struct av1_film_grain {
		bool apply = false;
		int32_t seed = 0;
		bool update = true;
		int32_t num_y = 0;
		int32_t y_value [ 16 ] = { };
		int32_t y_scaling [ 16 ] = { };
		bool chroma_from_luma = false;
		int32_t num_cb = 0;
		int32_t cb_value [ 16 ] = { };
		int32_t cb_scaling [ 16 ] = { };
		int32_t num_cr = 0;
		int32_t cr_value [ 16 ] = { };
		int32_t cr_scaling [ 16 ] = { };
		int32_t scaling_shift = 8;
		int32_t ar_lag = 0;
		int32_t ar_y [ 24 ] = { };
		int32_t ar_cb [ 25 ] = { };
		int32_t ar_cr [ 25 ] = { };
		int32_t ar_shift = 6;
		int32_t grain_scale_shift = 0;
		int32_t cb_mult = 0;
		int32_t cb_luma_mult = 0;
		int32_t cb_offset = 0;
		int32_t cr_mult = 0;
		int32_t cr_luma_mult = 0;
		int32_t cr_offset = 0;
		bool overlap = false;
		bool clip_restricted = false;
	};

	struct av1_sequence {
		bool valid = false;
		int32_t profile = 0;
		bool still = false;
		bool reduced = false;
		int32_t operating_idc = 0;
		bool timing_info = false;
		bool equal_interval = false;
		bool decoder_model = false;
		int32_t removal_length = 0;
		int32_t presentation_length = 0;
		bool op_model_present = false;
		int32_t width_bits = 0;
		int32_t height_bits = 0;
		int32_t max_width = 0;
		int32_t max_height = 0;
		bool frame_ids = false;
		int32_t delta_id_length = 0;
		int32_t id_length = 0;
		bool use_128 = false;
		bool filter_intra = false;
		bool intra_edge = false;
		bool interintra = false;
		bool masked_compound = false;
		bool warped_motion = false;
		bool dual_filter = false;
		bool order_hint = false;
		bool jnt_comp = false;
		bool ref_frame_mvs = false;
		int32_t screen_tools = 2;
		int32_t integer_mv = 2;
		int32_t order_bits = 0;
		bool superres = false;
		bool cdef = false;
		bool restoration = false;
		int32_t depth = 8;
		bool mono = false;
		int32_t primaries = 2;
		int32_t transfer = 2;
		int32_t matrix = 2;
		bool full_range = false;
		int32_t sub_x = 1;
		int32_t sub_y = 1;
		bool separate_uv = false;
		bool film_grain = false;
		int32_t op_count = 1;
		int32_t op_idc [ 32 ] = { };
		bool op_model [ 32 ] = { };
	};

	struct av1_cdfs {
		uint16_t kf_y_mode [ 5 ] [ 5 ] [ 14 ] = { };
		uint16_t y_mode [ 4 ] [ 14 ] = { };
		uint16_t uv_mode [ 2 ] [ 13 ] [ 15 ] = { };
		uint16_t angle_delta [ 8 ] [ 8 ] = { };
		uint16_t intrabc [ 3 ] = { };
		uint16_t partition [ 20 ] [ 11 ] = { };
		uint16_t interp [ 16 ] [ 4 ] = { };
		uint16_t motion_mode [ 22 ] [ 4 ] = { };
		uint16_t obmc [ 22 ] [ 3 ] = { };
		uint16_t cfl_sign [ 9 ] = { };
		uint16_t cfl_alpha [ 6 ] [ 17 ] = { };
		uint16_t comp_bwdref [ 3 ] [ 2 ] [ 3 ] = { };
		uint16_t comp_group [ 6 ] [ 3 ] = { };
		uint16_t comp_inter [ 5 ] [ 3 ] = { };
		uint16_t comp_ref [ 3 ] [ 3 ] [ 3 ] = { };
		uint16_t comp_ref_type [ 5 ] [ 3 ] = { };
		uint16_t compound_idx [ 6 ] [ 3 ] = { };
		uint16_t compound_type [ 22 ] [ 3 ] = { };
		uint16_t delta_lf [ 5 ] = { };
		uint16_t delta_lf_multi [ 4 ] [ 5 ] = { };
		uint16_t delta_q [ 5 ] = { };
		uint16_t drl [ 3 ] [ 3 ] = { };
		uint16_t filter_intra [ 22 ] [ 3 ] = { };
		uint16_t filter_intra_mode [ 6 ] = { };
		uint16_t compound_mode [ 8 ] [ 9 ] = { };
		uint16_t inter_tx [ 4 ] [ 4 ] [ 17 ] = { };
		uint16_t interintra [ 4 ] [ 3 ] = { };
		uint16_t interintra_mode [ 4 ] [ 5 ] = { };
		uint16_t intra_tx [ 3 ] [ 4 ] [ 13 ] [ 8 ] = { };
		uint16_t intra_inter [ 4 ] [ 3 ] = { };
		uint16_t newmv [ 6 ] [ 3 ] = { };
		uint16_t palette_uv_color [ 7 ] [ 5 ] [ 9 ] = { };
		uint16_t palette_uv_mode [ 2 ] [ 3 ] = { };
		uint16_t palette_uv_size [ 7 ] [ 8 ] = { };
		uint16_t palette_y_color [ 7 ] [ 5 ] [ 9 ] = { };
		uint16_t palette_y_mode [ 7 ] [ 3 ] [ 3 ] = { };
		uint16_t palette_y_size [ 7 ] [ 8 ] = { };
		uint16_t refmv [ 6 ] [ 3 ] = { };
		uint16_t segment_pred [ 3 ] [ 3 ] = { };
		uint16_t sgrproj [ 3 ] = { };
		uint16_t single_ref [ 3 ] [ 6 ] [ 3 ] = { };
		uint16_t skip_mode [ 3 ] [ 3 ] = { };
		uint16_t skip [ 3 ] [ 3 ] = { };
		uint16_t segment_tree [ 3 ] [ 9 ] = { };
		uint16_t restore_type [ 4 ] = { };
		uint16_t tx_size [ 4 ] [ 3 ] [ 4 ] = { };
		uint16_t txfm_split [ 21 ] [ 3 ] = { };
		uint16_t uni_comp_ref [ 3 ] [ 3 ] [ 3 ] = { };
		uint16_t wedge_index [ 22 ] [ 17 ] = { };
		uint16_t wedge_interintra [ 22 ] [ 3 ] = { };
		uint16_t wiener [ 3 ] = { };
		uint16_t zeromv [ 2 ] [ 3 ] = { };
		uint16_t base_eob [ 5 ] [ 2 ] [ 4 ] [ 4 ] = { };
		uint16_t base [ 5 ] [ 2 ] [ 42 ] [ 5 ] = { };
		uint16_t lps [ 5 ] [ 2 ] [ 21 ] [ 5 ] = { };
		uint16_t dc_sign [ 2 ] [ 3 ] [ 3 ] = { };
		uint16_t eob_extra [ 5 ] [ 2 ] [ 9 ] [ 3 ] = { };
		uint16_t eob1024 [ 2 ] [ 2 ] [ 12 ] = { };
		uint16_t eob128 [ 2 ] [ 2 ] [ 9 ] = { };
		uint16_t eob16 [ 2 ] [ 2 ] [ 6 ] = { };
		uint16_t eob256 [ 2 ] [ 2 ] [ 10 ] = { };
		uint16_t eob32 [ 2 ] [ 2 ] [ 7 ] = { };
		uint16_t eob512 [ 2 ] [ 2 ] [ 11 ] = { };
		uint16_t eob64 [ 2 ] [ 2 ] [ 8 ] = { };
		uint16_t txb_skip [ 5 ] [ 13 ] [ 3 ] = { };
		uint16_t mv_joints [ 2 ] [ 5 ] = { };
		uint16_t mv_class [ 2 ] [ 2 ] [ 12 ] = { };
		uint16_t mv_class0_fp [ 2 ] [ 2 ] [ 2 ] [ 5 ] = { };
		uint16_t mv_fp [ 2 ] [ 2 ] [ 5 ] = { };
		uint16_t mv_sign [ 2 ] [ 2 ] [ 3 ] = { };
		uint16_t mv_class0_hp [ 2 ] [ 2 ] [ 3 ] = { };
		uint16_t mv_hp [ 2 ] [ 2 ] [ 3 ] = { };
		uint16_t mv_class0 [ 2 ] [ 2 ] [ 3 ] = { };
		uint16_t mv_bits [ 2 ] [ 2 ] [ 10 ] [ 3 ] = { };
	};

	struct av1_loop_params {
		int32_t level [ 4 ] = { };
		int32_t sharpness = 0;
		bool delta_enabled = false;
		int32_t ref_deltas [ 8 ] = { 1, 0, 0, 0, -1, 0, -1, -1 };
		int32_t mode_deltas [ 2 ] = { };
	};

	struct av1_segmentation {
		bool enabled = false;
		bool update_map = false;
		bool temporal = false;
		bool enabled_features [ 8 ] [ 8 ] = { };
		int32_t data [ 8 ] [ 8 ] = { };
		bool pre_skip = false;
		int32_t last_active = 0;
	};

	struct av1_header {
		bool show_existing = false;
		int32_t existing_slot = 0;
		int32_t frame_type = 0;
		bool intra = true;
		bool show = true;
		bool showable = false;
		bool error_resilient = false;
		bool disable_cdf_update = false;
		bool screen_tools = false;
		bool integer_mv = false;
		int32_t frame_id = 0;
		bool size_override = false;
		int32_t order_hint = 0;
		int32_t primary_ref = 7;
		int32_t refresh = 0;
		bool allow_intrabc = false;
		int32_t ref_idx [ 7 ] = { };
		bool high_precision_mv = false;
		int32_t interp = 0;
		bool motion_switchable = false;
		bool use_ref_mvs = false;
		bool disable_frame_end_update = false;
		int32_t width = 0;
		int32_t height = 0;
		int32_t upscaled_width = 0;
		int32_t render_width = 0;
		int32_t render_height = 0;
		bool superres = false;
		int32_t superres_denom = 8;
		int32_t mi_cols = 0;
		int32_t mi_rows = 0;
		int32_t tile_cols = 1;
		int32_t tile_rows = 1;
		int32_t tile_cols_log2 = 0;
		int32_t tile_rows_log2 = 0;
		int32_t col_starts [ 65 ] = { };
		int32_t row_starts [ 65 ] = { };
		int32_t context_tile = 0;
		int32_t tile_size_bytes = 4;
		int32_t base_q = 0;
		int32_t delta_q [ 3 ] [ 2 ] = { };
		bool qmatrix = false;
		int32_t qm [ 3 ] = { 15, 15, 15 };
		av1_segmentation segments;
		bool delta_q_present = false;
		int32_t delta_q_res = 0;
		bool delta_lf_present = false;
		int32_t delta_lf_res = 0;
		bool delta_lf_multi = false;
		bool coded_lossless = false;
		bool all_lossless = false;
		bool lossless [ 8 ] = { };
		int32_t seg_qm [ 3 ] [ 8 ] = { };
		av1_loop_params loop;
		int32_t cdef_damping = 3;
		int32_t cdef_bits = 0;
		int32_t cdef_y [ 8 ] [ 2 ] = { };
		int32_t cdef_uv [ 8 ] [ 2 ] = { };
		int32_t restore_type [ 3 ] = { };
		int32_t restore_size [ 3 ] = { };
		bool uses_lr = false;
		int32_t tx_mode = 0;
		bool reference_select = false;
		bool skip_mode = false;
		int32_t skip_frames [ 2 ] = { };
		bool allow_warped = false;
		bool reduced_tx = false;
		int32_t gm_type [ 8 ] = { };
		int32_t gm_params [ 8 ] [ 6 ] = { };
		av1_film_grain grain;
		int32_t order_hints [ 8 ] = { };
		int32_t sign_bias [ 8 ] = { };
	};

	struct av1_frame {
		int32_t width = 0;
		int32_t height = 0;
		int32_t upscaled_width = 0;
		int32_t render_width = 0;
		int32_t render_height = 0;
		int32_t mi_cols = 0;
		int32_t mi_rows = 0;
		int32_t depth = 8;
		int32_t sub_x = 1;
		int32_t sub_y = 1;
		bool mono = false;
		int32_t frame_type = 0;
		int32_t order_hint = 0;
		int32_t saved_order_hints [ 8 ] = { };
		int32_t stride [ 3 ] = { };
		int32_t plane_width [ 3 ] = { };
		int32_t plane_height [ 3 ] = { };
		base::list < uint16_t > planes [ 3 ];
		base::list < int8_t > mf_refs;
		base::list < int16_t > mf_mvs;
		base::list < uint8_t > segment_ids;
		int32_t gm_params [ 8 ] [ 6 ] = { };
		av1_loop_params loop;
		av1_segmentation segments;
		av1_film_grain grain;
		av1_cdfs cdfs;
		bool showable = false;
		int32_t users = 0;
		int32_t frame_id = 0;
		int32_t matrix = 2;
		bool full_range = false;
	};

	struct av1_mi {
		uint8_t size = 0;
		uint8_t y_mode = 0;
		uint8_t uv_mode = 0;
		uint8_t skip = 0;
		uint8_t skip_mode = 0;
		uint8_t is_inter = 0;
		uint8_t intrabc = 0;
		uint8_t segment = 0;
		uint8_t tx_size = 0;
		uint8_t inter_tx = 0;
		uint8_t palette [ 2 ] = { };
		uint8_t interp [ 2 ] = { };
		uint8_t comp_group = 0;
		uint8_t compound_idx = 0;
		uint8_t motion_mode = 0;
		int8_t ref [ 2 ] = { 0, -1 };
		int16_t mv [ 2 ] [ 2 ] = { };
		int8_t delta_lf [ 4 ] = { };
	};

	struct av1_candidate {
		int16_t mv [ 2 ] [ 2 ] = { };
		int32_t weight = 0;
	};

	struct av1_block {
		int32_t row = 0;
		int32_t col = 0;
		int32_t size = 0;
		int32_t w4 = 1;
		int32_t h4 = 1;
		bool has_chroma = true;
		bool avail_u = false;
		bool avail_l = false;
		bool avail_u_chroma = false;
		bool avail_l_chroma = false;
		int32_t partition = 0;
		bool first_horizontal = true;
		bool last_vertical = true;
		bool skip = false;
		bool skip_mode = false;
		bool is_inter = false;
		bool intrabc = false;
		int32_t segment = 0;
		bool lossless = false;
		int32_t y_mode = 0;
		int32_t uv_mode = 0;
		int32_t angle_y = 0;
		int32_t angle_uv = 0;
		int32_t cfl_u = 0;
		int32_t cfl_v = 0;
		bool filter_intra = false;
		int32_t filter_intra_mode = 0;
		int32_t palette_y = 0;
		int32_t palette_uv = 0;
		uint16_t palette_colors [ 3 ] [ 8 ] = { };
		int32_t tx_size = 0;
		int32_t ref [ 2 ] = { 0, -1 };
		int32_t mv [ 2 ] [ 2 ] = { };
		int32_t interp [ 2 ] = { };
		int32_t motion_mode = 0;
		bool interintra = false;
		int32_t interintra_mode = 0;
		bool wedge_interintra = false;
		int32_t wedge_index = 0;
		int32_t wedge_sign = 0;
		int32_t mask_type = 0;
		int32_t compound_type = 2;
		int32_t comp_group = 0;
		int32_t compound_idx = 1;
		int32_t ref_mv_idx = 0;
		int32_t num_mv_found = 0;
		int32_t new_mv_count = 0;
		av1_candidate stack [ 8 ];
		int32_t global_mvs [ 2 ] [ 2 ] = { };
		int32_t drl_ctx [ 8 ] = { };
		int32_t new_mv_ctx = 0;
		int32_t ref_mv_ctx = 0;
		int32_t zero_mv_ctx = 0;
		int32_t num_samples = 0;
		int32_t num_samples_scanned = 0;
		int32_t candidates [ 8 ] [ 4 ] = { };
		int32_t warp [ 6 ] = { };
		bool warp_valid = false;
	};

	struct av1_grain_state {
		uint32_t random = 0;
		int32_t luma [ 73 ] [ 82 ] = { };
		int32_t cb [ 73 ] [ 82 ] = { };
		int32_t cr [ 73 ] [ 82 ] = { };
		int32_t lut [ 3 ] [ 256 ] = { };
		int32_t low = 0;
		int32_t high = 0;
		base::list < int32_t > stripes [ 3 ];
	};

	struct av1_lane {
		av1_cdfs cdfs;
		av1_symbols symbols;
		av1_block block;
		base::list < uint8_t > above_level [ 3 ];
		base::list < uint8_t > above_dc [ 3 ];
		base::list < uint8_t > above_seg_pred;
		base::list < uint8_t > left_level [ 3 ];
		base::list < uint8_t > left_dc [ 3 ];
		base::list < uint8_t > left_seg_pred;
		uint8_t block_decoded [ 3 ] [ 34 ] [ 34 ] = { };
		int32_t coefficients [ 64 * 64 ] = { };
		int32_t tx_type = 0;
		int32_t tile_row_start = 0;
		int32_t tile_row_end = 0;
		int32_t tile_col_start = 0;
		int32_t tile_col_end = 0;
		int32_t current_q = 0;
		int32_t delta_lf [ 4 ] = { };
		bool read_deltas = false;
		uint8_t color_map [ 2 ] [ 64 * 64 ] = { };
		int32_t ref_wiener [ 3 ] [ 2 ] [ 3 ] = { };
		int32_t ref_sgr [ 3 ] [ 2 ] = { };
		int32_t max_luma_w = 0;
		int32_t max_luma_h = 0;
		int32_t residual [ 64 * 64 ] = { };
		int32_t predictions [ 2 ] [ 128 * 128 ] = { };
		int32_t intermediate [ 272 * 128 ] = { };
		int32_t overlap [ 128 * 128 ] = { };
		uint8_t mask [ 128 * 128 ] = { };
		const uint8_t* data = nullptr;
		int64_t size = 0;
		int32_t tile = 0;
		bool corrupt = false;
	};

	struct av1_decoder {
		av1_sequence sequence;
		av1_header header;
		av1_frame pool [ av1_pool_size ];
		int32_t ref_map [ 8 ] = { -1, -1, -1, -1, -1, -1, -1, -1 };
		bool ref_valid [ 8 ] = { };
		int32_t current = -1;
		int32_t shown = -1;
		int32_t temporal_id = 0;
		int32_t spatial_id = 0;
		bool seen_header = false;
		int32_t tile_num = 0;
		int32_t prev_gm [ 8 ] [ 6 ] = { };
		av1_cdfs frame_cdfs;
		av1_cdfs saved_cdfs;
		base::list < av1_lane > lanes;
		base::list < av1_mi > mis;
		base::list < uint16_t > mi_palette;
		base::list < uint8_t > segment_map;
		base::list < uint8_t > prev_segments;
		base::list < int8_t > cdef_idx;
		int32_t cdef_cols = 0;
		base::list < uint8_t > tx_types;
		base::list < uint8_t > restore_types [ 3 ];
		base::list < int8_t > restore_wiener [ 3 ];
		base::list < int8_t > restore_sgr [ 3 ];
		base::list < uint8_t > restore_sets [ 3 ];
		int32_t restore_cols [ 3 ] = { };
		int32_t restore_rows [ 3 ] = { };
		base::list < int16_t > motion_field;
		base::list < int8_t > motion_offset;
		base::list < uint8_t > lf_tx_sizes [ 3 ];
		int32_t lf_stride [ 3 ] = { };
		av1_frame work [ 2 ];
		av1_frame grained;
		av1_grain_state grain_state;
		int32_t output = -1;
		bool output_grain = false;
		int32_t filters = 7;
		bool corrupt = false;
	};
}