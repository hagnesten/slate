#pragma once

#include "base/list/list.h"
#include "base/bits/bits.h"
#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	constexpr int32_t hevc_pool_size = 20;

	constexpr int32_t hevc_contexts = 179;

	constexpr int32_t hevc_sao_merge = 0;

	constexpr int32_t hevc_sao_type = 1;

	constexpr int32_t hevc_split_cu = 2;

	constexpr int32_t hevc_bypass_flag = 5;

	constexpr int32_t hevc_skip_flag = 6;

	constexpr int32_t hevc_qp_delta = 9;

	constexpr int32_t hevc_pred_mode = 12;

	constexpr int32_t hevc_part_mode = 13;

	constexpr int32_t hevc_prev_intra = 17;

	constexpr int32_t hevc_chroma_mode = 18;

	constexpr int32_t hevc_merge_flag = 20;

	constexpr int32_t hevc_merge_index = 21;

	constexpr int32_t hevc_inter_dir = 22;

	constexpr int32_t hevc_ref_index = 27;

	constexpr int32_t hevc_mvd_greater0 = 31;

	constexpr int32_t hevc_mvd_greater1 = 34;

	constexpr int32_t hevc_mvp_flag = 35;

	constexpr int32_t hevc_no_residual = 36;

	constexpr int32_t hevc_split_transform = 37;

	constexpr int32_t hevc_cbf_luma = 40;

	constexpr int32_t hevc_cbf_chroma = 42;

	constexpr int32_t hevc_transform_skip = 47;

	constexpr int32_t hevc_rdpcm_flag = 49;

	constexpr int32_t hevc_rdpcm_dir = 51;

	constexpr int32_t hevc_last_x = 53;

	constexpr int32_t hevc_last_y = 71;

	constexpr int32_t hevc_group_flag = 89;

	constexpr int32_t hevc_significant = 93;

	constexpr int32_t hevc_greater1 = 137;

	constexpr int32_t hevc_greater2 = 161;

	constexpr int32_t hevc_res_scale = 167;

	constexpr int32_t hevc_res_sign = 175;

	constexpr int32_t hevc_chroma_qp_flag = 177;

	constexpr int32_t hevc_chroma_qp_index = 178;

	constexpr int32_t hevc_slice_b = 0;

	constexpr int32_t hevc_slice_p = 1;

	constexpr int32_t hevc_slice_i = 2;

	constexpr uint8_t hevc_cell_skip = 1;

	constexpr uint8_t hevc_cell_intra = 2;

	constexpr uint8_t hevc_cell_bypass = 4;

	constexpr uint8_t hevc_cell_pcm = 8;

	constexpr uint8_t hevc_cell_coded = 16;

	constexpr uint8_t hevc_cell_nonzero = 32;

	constexpr uint8_t hevc_cell_unfiltered = 64;

	constexpr uint8_t hevc_ctx_map [ 16 ] = { 0, 1, 4, 5, 2, 3, 4, 5, 6, 6, 8, 8, 7, 7, 8, 8 };

	constexpr int32_t hevc_level_scale [ 6 ] = { 40, 45, 51, 57, 64, 72 };

	constexpr int32_t hevc_chroma_qp [ 14 ] = { 29, 30, 31, 32, 33, 33, 34, 34, 35, 35, 36, 36, 37, 37 };

	struct hevc_rps {
		int32_t negatives = 0;
		int32_t positives = 0;
		int32_t deltas [ 32 ] = { };
		bool used [ 32 ] = { };
	};

	struct hevc_scaling {
		uint8_t lists [ 4 ] [ 6 ] [ 64 ] = { };
		uint8_t dc [ 4 ] [ 6 ] = { };
	};

	struct hevc_sps {
		bool valid = false;
		int32_t profile = 1;
		int32_t max_sub_layers = 1;
		int32_t chroma_format = 1;
		bool separate_planes = false;
		int32_t chroma_array = 1;
		int32_t sub_x = 1;
		int32_t sub_y = 1;
		int32_t width = 0;
		int32_t height = 0;
		int32_t crop_left = 0;
		int32_t crop_right = 0;
		int32_t crop_top = 0;
		int32_t crop_bottom = 0;
		int32_t depth = 8;
		int32_t chroma_depth = 8;
		int32_t poc_bits = 4;
		int32_t max_dec [ 8 ] = { };
		int32_t reorder [ 8 ] = { };
		int32_t latency [ 8 ] = { };
		int32_t log2_min_cb = 3;
		int32_t log2_ctb = 4;
		int32_t log2_min_tb = 2;
		int32_t log2_max_tb = 5;
		int32_t depth_inter = 0;
		int32_t depth_intra = 0;
		bool scaling_enabled = false;
		hevc_scaling scaling;
		bool amp = false;
		bool sao = false;
		bool pcm = false;
		int32_t pcm_depth = 8;
		int32_t pcm_chroma_depth = 8;
		int32_t log2_min_pcm = 3;
		int32_t log2_max_pcm = 3;
		bool pcm_loop_off = false;
		int32_t rps_count = 0;
		hevc_rps rps [ 65 ];
		bool long_term = false;
		int32_t lt_count = 0;
		int32_t lt_poc [ 33 ] = { };
		bool lt_used [ 33 ] = { };
		bool temporal_mvp = false;
		bool strong_smoothing = false;
		bool skip_rotation = false;
		bool skip_context = false;
		bool implicit_rdpcm = false;
		bool explicit_rdpcm = false;
		bool extended_precision = false;
		bool smoothing_off = false;
		bool high_offsets = false;
		bool persistent_rice = false;
		bool bypass_align = false;
		int32_t matrix = 2;
		bool full_range = false;
		int32_t ctb_cols = 0;
		int32_t ctb_rows = 0;
		int32_t min_cb_cols = 0;
		int32_t min_cb_rows = 0;
	};

	struct hevc_pps {
		bool valid = false;
		int32_t sps_id = 0;
		bool dependent_slices = false;
		bool output_flag_present = false;
		int32_t extra_bits = 0;
		bool sign_hiding = false;
		bool cabac_init_present = false;
		int32_t ref_default [ 2 ] = { 1, 1 };
		int32_t init_qp = 26;
		bool constrained_intra = false;
		bool transform_skip = false;
		bool qp_delta_enabled = false;
		int32_t qp_delta_depth = 0;
		int32_t cb_offset = 0;
		int32_t cr_offset = 0;
		bool slice_chroma_offsets = false;
		bool weighted = false;
		bool weighted_bi = false;
		bool transquant_bypass = false;
		bool tiles = false;
		bool wpp = false;
		int32_t tile_cols = 1;
		int32_t tile_rows = 1;
		bool uniform = true;
		int32_t col_widths [ 64 ] = { };
		int32_t row_heights [ 64 ] = { };
		bool filter_across_tiles = true;
		bool filter_across_slices = false;
		bool deblock_override = false;
		bool deblock_off = false;
		int32_t beta_offset = 0;
		int32_t tc_offset = 0;
		bool scaling_present = false;
		hevc_scaling scaling;
		bool list_modification = false;
		int32_t merge_level = 2;
		bool header_extension = false;
		int32_t log2_max_skip = 2;
		bool cross_component = false;
		bool chroma_qp_lists = false;
		int32_t chroma_qp_depth = 0;
		int32_t chroma_list_size = 0;
		int32_t cb_list [ 6 ] = { };
		int32_t cr_list [ 6 ] = { };
		int32_t sao_shift_luma = 0;
		int32_t sao_shift_chroma = 0;
	};

	struct hevc_weights {
		int32_t luma_log2 = 0;
		int32_t chroma_log2 = 0;
		int32_t luma_weight [ 2 ] [ 16 ] = { };
		int32_t luma_offset [ 2 ] [ 16 ] = { };
		int32_t chroma_weight [ 2 ] [ 16 ] [ 2 ] = { };
		int32_t chroma_offset [ 2 ] [ 16 ] [ 2 ] = { };
	};

	struct hevc_slice {
		bool first = true;
		bool no_output_prior = false;
		int32_t pps_id = 0;
		bool dependent = false;
		int32_t address = 0;
		int32_t address_rs = 0;
		int32_t type = hevc_slice_i;
		bool output = true;
		int32_t plane = 0;
		int32_t poc_lsb = 0;
		hevc_rps rps;
		int32_t lt_count = 0;
		int32_t lt_poc [ 33 ] = { };
		bool lt_used [ 33 ] = { };
		bool lt_msb [ 33 ] = { };
		int32_t lt_cycle [ 33 ] = { };
		bool temporal_mvp = false;
		bool sao_luma = false;
		bool sao_chroma = false;
		int32_t refs [ 2 ] = { };
		bool modify [ 2 ] = { };
		int32_t list_entry [ 2 ] [ 16 ] = { };
		bool mvd_l1_zero = false;
		bool cabac_init = false;
		bool collocated_l0 = true;
		int32_t collocated_ref = 0;
		hevc_weights weights;
		int32_t max_merge = 5;
		int32_t qp = 26;
		int32_t cb_offset = 0;
		int32_t cr_offset = 0;
		bool chroma_qp_offsets = false;
		bool deblock_off = false;
		int32_t beta_offset = 0;
		int32_t tc_offset = 0;
		bool filter_across_slices = false;
		int64_t data_at = 0;
		int32_t list [ 2 ] [ 16 ] = { };
		int32_t list_poc [ 2 ] [ 16 ] = { };
		bool list_long [ 2 ] [ 16 ] = { };
	};

	struct hevc_filter_slice {
		bool deblock_off = false;
		int32_t beta_offset = 0;
		int32_t tc_offset = 0;
		bool across = false;
		int32_t address_rs = 0;
	};

	struct hevc_motion {
		int16_t mv [ 2 ] [ 2 ] = { };
		int8_t ref [ 2 ] = { -1, -1 };
		int32_t poc [ 2 ] = { };
		bool long_term [ 2 ] = { };
	};

	struct hevc_picture {
		int32_t width = 0;
		int32_t height = 0;
		int32_t chroma_width = 0;
		int32_t chroma_height = 0;
		int32_t chroma_format = 1;
		int32_t depth = 8;
		int32_t chroma_depth = 8;
		int32_t crop_left = 0;
		int32_t crop_right = 0;
		int32_t crop_top = 0;
		int32_t crop_bottom = 0;
		int32_t matrix = 2;
		bool full_range = false;
		int32_t stride [ 3 ] = { };
		base::list < uint16_t > planes [ 3 ];
		base::list < hevc_motion > motion;
		int32_t motion_stride = 0;
		int32_t poc = 0;
		int32_t sequence = 0;
		bool short_term = false;
		bool long_term = false;
		bool output_needed = false;
		bool decoding = false;
		bool missing = false;
		bool held = false;
	};

	struct hevc_sao {
		int32_t type [ 3 ] = { };
		int32_t band [ 3 ] = { };
		int32_t eo_class [ 3 ] = { };
		int32_t offsets [ 3 ] [ 4 ] = { };
	};

	struct hevc_cell {
		uint8_t intra_mode = 1;
		int8_t qp = 0;
		uint8_t depth = 0;
		uint8_t flags = 0;
	};

	struct hevc_unit {
		int32_t x = 0;
		int32_t y = 0;
		int32_t log2 = 3;
		bool intra = false;
		bool skip = false;
		bool bypass = false;
		bool pcm = false;
		int32_t part = 0;
		int32_t luma_modes [ 4 ] = { };
		int32_t chroma_modes [ 4 ] = { };
		int32_t chroma_syntax [ 4 ] = { };
		int32_t qp = 0;
		int32_t cb_offset = 0;
		int32_t cr_offset = 0;
		int32_t res_scale = 0;
	};

	struct hevc_block {
		int32_t component = 0;
		int32_t log2 = 2;
		int32_t mode = -1;
		bool transform_skip = false;
		bool explicit_rdpcm = false;
		int32_t rdpcm_dir = 0;
	};

	struct hevc_decoder {
		hevc_sps sequences [ 16 ];
		hevc_pps sets [ 64 ];
		hevc_slice slice;
		const hevc_sps* sps = nullptr;
		const hevc_pps* pps = nullptr;
		hevc_picture pool [ hevc_pool_size ];
		int32_t current = -1;
		int32_t sequence = 0;
		int32_t prev_tid0_poc = 0;
		bool first_picture = true;
		bool after_eos = true;
		bool skip_rasl = false;
		bool no_rasl_output = false;
		bool skipping = false;
		bool picture_output = true;
		int32_t nal_type = 0;
		int32_t temporal_id = 0;
		int32_t poc = 0;
		bool no_backward = false;
		int32_t st_before [ 16 ] = { };
		int32_t st_after [ 16 ] = { };
		int32_t lt_current [ 16 ] = { };
		int32_t before_count = 0;
		int32_t after_count = 0;
		int32_t long_count = 0;
		base::list < int32_t > ready;
		base::list < int32_t > deferred;
		base::list < int32_t > rs_to_ts;
		base::list < int32_t > ts_to_rs;
		base::list < int32_t > tile_id;
		base::list < int32_t > col_bounds;
		base::list < int32_t > row_bounds;
		base::list < int32_t > min_tb_zs;
		int32_t min_tb_cols = 0;
		base::list < int32_t > ctb_slice;
		base::list < int32_t > ctb_slice_rs;
		base::list < hevc_filter_slice > filters;
		base::list < hevc_sao > sao;
		base::list < hevc_cell > cells;
		int32_t cell_cols = 0;
		int32_t cell_rows = 0;
		base::list < uint8_t > edges [ 2 ];
		base::list < uint16_t > scratch [ 3 ];
		base::list < uint8_t > rbsp;
		avc_cabac cabac;
		uint8_t wpp_states [ hevc_contexts ] = { };
		int32_t wpp_stats [ 4 ] = { };
		uint8_t ds_states [ hevc_contexts ] = { };
		int32_t ds_stats [ 4 ] = { };
		int32_t stats [ 4 ] = { };
		int32_t ctb_addr_ts = 0;
		int32_t ctb_addr_rs = 0;
		int32_t qg_x = 0;
		int32_t qg_y = 0;
		int32_t qp_pred = 26;
		int32_t last_qp = 26;
		bool qp_delta_coded = false;
		int32_t qp_delta = 0;
		bool chroma_offset_coded = false;
		int32_t cu_cb_offset = 0;
		int32_t cu_cr_offset = 0;
		bool first_qg_in_slice = true;
		bool first_qg_in_tile = false;
		bool first_qg_in_row = false;
		int32_t coefficients [ 32 * 32 ] = { };
		int32_t residual [ 3 ] [ 32 * 32 ] = { };
		int32_t prediction [ 2 ] [ 64 * 64 ] = { };
		bool corrupt = false;
	};
}