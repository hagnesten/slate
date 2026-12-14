#pragma once

#include "base/list/list.h"
#include "media/video/vp8/vp8.h"

namespace media {
	constexpr int32_t vp9_intra = 0;

	constexpr int32_t vp9_last = 1;

	constexpr int32_t vp9_golden = 2;

	constexpr int32_t vp9_altref = 3;

	constexpr int32_t vp9_dc = 0;

	constexpr int32_t vp9_tm = 9;

	constexpr int32_t vp9_nearest = 10;

	constexpr int32_t vp9_near = 11;

	constexpr int32_t vp9_zero = 12;

	constexpr int32_t vp9_new = 13;

	constexpr int32_t vp9_switchable = 4;

	constexpr int32_t vp9_select = 4;

	constexpr int32_t vp9_single = 0;

	constexpr int32_t vp9_compound = 1;

	constexpr int32_t vp9_either = 2;

	constexpr int32_t vp9_pool_size = 10;

	struct vp9_mv {
		int16_t row = 0;
		int16_t col = 0;
	};

	struct vp9_block {
		uint8_t size = 0;
		uint8_t mode = 0;
		uint8_t uv_mode = 0;
		uint8_t skip = 0;
		uint8_t tx = 0;
		uint8_t segment = 0;
		uint8_t predicted = 0;
		uint8_t filter = 0;
		int8_t ref [ 2 ] = { 0, -1 };
		vp9_mv mv [ 2 ];
		uint8_t sub_modes [ 4 ] = { };
		vp9_mv sub_mvs [ 4 ] [ 2 ];
	};

	struct vp9_motion {
		int8_t ref [ 2 ] = { 0, -1 };
		vp9_mv mv [ 2 ];
	};

	struct vp9_probs {
		uint8_t tx8 [ 2 ] [ 1 ] = { };
		uint8_t tx16 [ 2 ] [ 2 ] = { };
		uint8_t tx32 [ 2 ] [ 3 ] = { };
		uint8_t coef [ 4 ] [ 2 ] [ 2 ] [ 6 ] [ 6 ] [ 3 ] = { };
		uint8_t skip [ 3 ] = { };
		uint8_t inter_mode [ 7 ] [ 3 ] = { };
		uint8_t interp [ 4 ] [ 2 ] = { };
		uint8_t is_inter [ 4 ] = { };
		uint8_t comp_mode [ 5 ] = { };
		uint8_t single_ref [ 5 ] [ 2 ] = { };
		uint8_t comp_ref [ 5 ] = { };
		uint8_t y_mode [ 4 ] [ 9 ] = { };
		uint8_t uv_mode [ 10 ] [ 9 ] = { };
		uint8_t partition [ 16 ] [ 3 ] = { };
		uint8_t mv_joint [ 3 ] = { };
		uint8_t mv_sign [ 2 ] = { };
		uint8_t mv_class [ 2 ] [ 10 ] = { };
		uint8_t mv_class0 [ 2 ] = { };
		uint8_t mv_bits [ 2 ] [ 10 ] = { };
		uint8_t mv_class0_fr [ 2 ] [ 2 ] [ 3 ] = { };
		uint8_t mv_fr [ 2 ] [ 3 ] = { };
		uint8_t mv_class0_hp [ 2 ] = { };
		uint8_t mv_hp [ 2 ] = { };
	};

	struct vp9_counts {
		uint32_t coef [ 4 ] [ 2 ] [ 2 ] [ 6 ] [ 6 ] [ 4 ] = { };
		uint32_t eob [ 4 ] [ 2 ] [ 2 ] [ 6 ] [ 6 ] = { };
		uint32_t skip [ 3 ] [ 2 ] = { };
		uint32_t tx8 [ 2 ] [ 2 ] = { };
		uint32_t tx16 [ 2 ] [ 3 ] = { };
		uint32_t tx32 [ 2 ] [ 4 ] = { };
		uint32_t inter_mode [ 7 ] [ 4 ] = { };
		uint32_t interp [ 4 ] [ 3 ] = { };
		uint32_t is_inter [ 4 ] [ 2 ] = { };
		uint32_t comp_mode [ 5 ] [ 2 ] = { };
		uint32_t single_ref [ 5 ] [ 2 ] [ 2 ] = { };
		uint32_t comp_ref [ 5 ] [ 2 ] = { };
		uint32_t y_mode [ 4 ] [ 10 ] = { };
		uint32_t uv_mode [ 10 ] [ 10 ] = { };
		uint32_t partition [ 16 ] [ 4 ] = { };
		uint32_t mv_joint [ 4 ] = { };
		uint32_t mv_sign [ 2 ] [ 2 ] = { };
		uint32_t mv_class [ 2 ] [ 11 ] = { };
		uint32_t mv_class0 [ 2 ] [ 2 ] = { };
		uint32_t mv_bits [ 2 ] [ 10 ] [ 2 ] = { };
		uint32_t mv_class0_fr [ 2 ] [ 2 ] [ 4 ] = { };
		uint32_t mv_fr [ 2 ] [ 4 ] = { };
		uint32_t mv_class0_hp [ 2 ] [ 2 ] = { };
		uint32_t mv_hp [ 2 ] [ 2 ] = { };
	};

	struct vp9_frame {
		int32_t width = 0;
		int32_t height = 0;
		int32_t ss_x = 1;
		int32_t ss_y = 1;
		int32_t depth = 8;
		int32_t stride [ 3 ] = { };
		int32_t rows [ 3 ] = { };
		base::list < uint16_t > planes [ 3 ];
		base::list < vp9_motion > motion;
		int32_t mi_cols = 0;
		int32_t mi_rows = 0;
		int32_t users = 0;
		bool intra_only = false;
	};

	struct vp9_segmentation {
		bool enabled = false;
		bool update_map = false;
		bool temporal = false;
		bool update_data = false;
		bool absolute = false;
		uint8_t tree [ 7 ] = { 255, 255, 255, 255, 255, 255, 255 };
		uint8_t predict [ 3 ] = { 255, 255, 255 };
		bool feature [ 8 ] [ 4 ] = { };
		int32_t data [ 8 ] [ 4 ] = { };
	};

	struct vp9_bits {
		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t position = 0;
	};

	struct vp9_tile {
		int32_t col_start = 0;
		int32_t col_end = 0;
		int32_t row_start = 0;
		int32_t row_end = 0;
	};

	struct vp9_lane {
		vp8_bools bools;
		vp9_tile tile;
		vp9_counts counts;
		uint8_t left_nonzero [ 3 ] [ 16 ] = { };
		uint8_t left_partition [ 8 ] = { };
		int32_t coefficients [ 32 * 32 ] = { };
		uint8_t token_cache [ 32 * 32 ] = { };
		const uint8_t* data = nullptr;
		int64_t size = 0;
		bool corrupt = false;
	};

	struct vp9_decoder {
		int32_t profile = 0;
		int32_t depth = 8;
		int32_t ss_x = 1;
		int32_t ss_y = 1;
		int32_t color_space = 0;
		int32_t color_range = 0;
		bool show_existing = false;
		bool key = true;
		bool last_key = true;
		bool show = true;
		bool last_show = false;
		bool error_resilient = false;
		bool intra_only = false;
		bool last_intra_only = false;
		int32_t reset_context = 0;
		int32_t refresh = 0;
		int32_t ref_index [ 3 ] = { };
		int32_t sign_bias [ 4 ] = { };
		int32_t width = 0;
		int32_t height = 0;
		int32_t last_width = 0;
		int32_t last_height = 0;
		int32_t render_width = 0;
		int32_t render_height = 0;
		bool allow_hp = false;
		int32_t interp = 0;
		bool refresh_context = false;
		bool parallel = true;
		int32_t context_index = 0;
		int32_t filter_level = 0;
		int32_t sharpness = 0;
		bool delta_enabled = false;
		int32_t ref_deltas [ 4 ] = { 1, 0, -1, -1 };
		int32_t mode_deltas [ 2 ] = { };
		int32_t base_q = 0;
		int32_t delta_y_dc = 0;
		int32_t delta_uv_dc = 0;
		int32_t delta_uv_ac = 0;
		bool lossless = false;
		vp9_segmentation segments;
		int32_t tile_cols_log2 = 0;
		int32_t tile_rows_log2 = 0;
		int32_t header_size = 0;
		int32_t tx_mode = 0;
		int32_t reference_mode = 0;
		int32_t fixed_ref = 0;
		int32_t var_ref [ 2 ] = { };
		int32_t mi_cols = 0;
		int32_t mi_rows = 0;
		int32_t sb_cols = 0;
		int32_t sb_rows = 0;
		bool use_prev_motion = false;
		vp9_probs probs;
		vp9_probs contexts [ 4 ];
		vp9_counts counts;
		int16_t y_dequant [ 8 ] [ 2 ] = { };
		int16_t uv_dequant [ 8 ] [ 2 ] = { };
		vp9_frame pool [ vp9_pool_size ];
		int32_t ref_map [ 8 ] = { -1, -1, -1, -1, -1, -1, -1, -1 };
		int32_t current = -1;
		int32_t prev_frame = -1;
		int32_t shown = -1;
		base::list < vp9_block > blocks;
		base::list < int32_t > grid;
		base::list < uint8_t > segment_map;
		base::list < uint8_t > last_segment_map;
		base::list < uint8_t > above_nonzero [ 3 ];
		base::list < uint8_t > above_partition;
		base::list < vp9_lane > lanes;
		bool corrupt = false;
	};

	uint32_t vp9_read_bits ( vp9_bits& from, int32_t count );

	int32_t vp9_read_signed ( vp9_bits& from, int32_t count );

	bool vp9_color_config ( vp9_decoder& into, vp9_bits& from );

	void vp9_frame_make ( vp9_frame& into, const vp9_decoder& with );

	void vp9_past_independence ( vp9_decoder& into );

	bool vp9_uncompressed_header ( vp9_decoder& into, vp9_bits& from );

	int32_t vp9_free_slot ( const vp9_decoder& with );

	void vp9_decode_block ( vp9_decoder& into, vp9_lane& lane, int32_t mi_row, int32_t mi_col, int32_t size );

	void vp9_decode_partition ( vp9_decoder& into, vp9_lane& lane, int32_t mi_row, int32_t mi_col, int32_t size, int32_t log4 );

	bool vp9_decode_tiles ( vp9_decoder& into, const uint8_t* data, int64_t size );

	bool vp9_frame_decode ( vp9_decoder& into, const uint8_t* data, int64_t size );

	int32_t vp9_superframe ( const uint8_t* data, int64_t size, int64_t* sizes );

	bool vp9_packet ( vp9_decoder& into, const uint8_t* data, int64_t size );

	bool vp9_packet_info ( const uint8_t* data, int64_t size, bool& key, bool& shown );

	struct vp9_tile_job {
		vp9_decoder* into = nullptr;
	};

	void vp9_tile_columns ( void* context, int32_t first, int32_t last );

	void vp9_decode_tile ( vp9_decoder& into, vp9_lane& lane );

	struct vp9_rgba_job {
		const vp9_decoder* from = nullptr;
		uint8_t* rgba = nullptr;
	};

	void vp9_to_rgba ( const vp9_decoder& from, uint8_t* rgba );

	void vp9_rgba_rows ( void* context, int32_t first, int32_t last );
}