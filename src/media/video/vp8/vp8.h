#pragma once

#include "base/list/list.h"

namespace media {
	constexpr int32_t vp8_side_limit = 16383;

	constexpr int32_t vp8_border = 32;

	constexpr int32_t vp8_b_pred = 4;

	constexpr int32_t vp8_nearest = 5;

	constexpr int32_t vp8_near = 6;

	constexpr int32_t vp8_zero = 7;

	constexpr int32_t vp8_new = 8;

	constexpr int32_t vp8_split = 9;

	constexpr int32_t vp8_last_frame = 1;

	constexpr int32_t vp8_golden_frame = 2;

	constexpr int32_t vp8_altref_frame = 3;

	struct vp8_mv {
		int32_t x = 0;
		int32_t y = 0;
	};

	struct vp8_bools {
		const uint8_t* data = nullptr;
		const uint8_t* end = nullptr;
		uint32_t value = 0;
		int32_t range = 255;
		int32_t count = 0;
	};

	struct vp8_quant {
		int32_t y_dc = 0;
		int32_t y_ac = 0;
		int32_t y2_dc = 0;
		int32_t y2_ac = 0;
		int32_t uv_dc = 0;
		int32_t uv_ac = 0;
	};

	struct vp8_block {
		uint8_t ymode = 0;
		uint8_t uvmode = 0;
		uint8_t segment = 0;
		bool skip = false;
		bool inner = false;
		uint8_t bmodes [ 16 ] = { };
		uint8_t ref = 0;
		vp8_mv mv;
		vp8_mv mvs [ 16 ];
	};

	struct vp8_picture {
		int32_t width = 0;
		int32_t height = 0;
		int32_t mb_w = 0;
		int32_t mb_h = 0;
		int32_t stride_y = 0;
		int32_t stride_c = 0;
		base::list < uint8_t > y;
		base::list < uint8_t > u;
		base::list < uint8_t > v;
	};

	struct vp8_decoder {
		vp8_bools first;
		vp8_bools parts [ 8 ];
		int32_t part_count = 1;
		bool segments = false;
		bool segment_map = false;
		bool segment_absolute = false;
		int32_t segment_quant [ 4 ] = { };
		int32_t segment_filter [ 4 ] = { };
		uint8_t segment_probs [ 3 ] = { 255, 255, 255 };
		bool simple = false;
		int32_t filter_level = 0;
		int32_t sharpness = 0;
		bool deltas = false;
		int32_t ref_deltas [ 4 ] = { };
		int32_t mode_deltas [ 4 ] = { };
		int32_t base_q = 0;
		int32_t q_deltas [ 5 ] = { };
		uint8_t probs [ 4 ] [ 8 ] [ 3 ] [ 11 ] = { };
		bool skip_enabled = false;
		int32_t skip_prob = 0;
		vp8_quant quants [ 4 ];
		base::list < uint8_t > above_modes;
		uint8_t left_modes [ 4 ] = { };
		base::list < uint8_t > above_nz;
		uint8_t left_nz [ 9 ] = { };
		base::list < vp8_block > blocks;
		vp8_picture picture;
		bool key = true;
		bool started = false;
		bool show = true;
		int32_t version = 0;
		uint8_t ymode_probs [ 4 ] = { };
		uint8_t uvmode_probs [ 3 ] = { };
		uint8_t mv_probs [ 2 ] [ 19 ] = { };
		uint8_t saved_probs [ 4 ] [ 8 ] [ 3 ] [ 11 ] = { };
		uint8_t saved_ymode [ 4 ] = { };
		uint8_t saved_uvmode [ 3 ] = { };
		uint8_t saved_mv [ 2 ] [ 19 ] = { };
		int32_t prob_intra = 0;
		int32_t prob_last = 0;
		int32_t prob_golden = 0;
		bool sign_bias [ 4 ] = { };
		bool refresh_golden = false;
		bool refresh_alt = false;
		bool refresh_last = false;
		bool refresh_probs = false;
		int32_t copy_golden = 0;
		int32_t copy_alt = 0;
		vp8_picture last;
		vp8_picture golden;
		vp8_picture altref;
		vp8_block outside;
		bool keep_references = true;
	};

	void vp8_bools_start ( vp8_bools& into, const uint8_t* data, int64_t size );

	int32_t vp8_bool ( vp8_bools& from, int32_t prob );

	uint32_t vp8_literal ( vp8_bools& from, int32_t bits );

	int32_t vp8_delta ( vp8_bools& from, int32_t bits );

	int32_t vp8_tree ( vp8_bools& from, const int8_t* tree, const uint8_t* probs );

	bool vp8_frame_header ( vp8_decoder& into, const uint8_t* data, int64_t size );

	void vp8_quant_setup ( vp8_decoder& into );

	void vp8_macro_header ( vp8_decoder& into, int32_t mx, vp8_block& info );

	int32_t vp8_mv_part ( vp8_bools& from, const uint8_t* probs );

	vp8_mv vp8_mv_read ( vp8_bools& from, const vp8_decoder& with );

	vp8_mv vp8_mv_clamp ( vp8_mv raw, int32_t mx, int32_t my, const vp8_picture& picture );

	const vp8_block& vp8_neighbor ( const vp8_decoder& with, int32_t mx, int32_t my );

	void vp8_near_mvs ( const vp8_decoder& with, int32_t mx, int32_t my, const vp8_block& info, vp8_mv* near, int32_t* counts );

	vp8_mv vp8_edge_mv ( const vp8_block& neighbor, int32_t sub );

	void vp8_split_read ( vp8_decoder& into, int32_t mx, int32_t my, vp8_block& info, vp8_mv best );

	void vp8_inter_header ( vp8_decoder& into, int32_t mx, int32_t my, vp8_block& info );

	void vp8_predict_block ( const vp8_picture& reference, int32_t plane, int32_t x, int32_t y, int32_t size, vp8_mv mv, const int32_t ( *filters ) [ 6 ], uint8_t* out, int32_t stride );

	void vp8_predict_inter ( vp8_decoder& into, int32_t mx, int32_t my, const vp8_block& info );

	bool vp8_frame ( vp8_decoder& into, const uint8_t* data, int64_t size );

	void vp8_references ( vp8_decoder& into );

	int32_t vp8_coefficients ( vp8_bools& from, const vp8_decoder& with, int32_t type, int32_t context, int32_t first, int32_t dc, int32_t ac, int16_t* out );

	bool vp8_residual ( vp8_decoder& into, vp8_bools& part, int32_t mx, vp8_block& info, int16_t* coefficients );

	void vp8_reconstruct ( vp8_decoder& into, int32_t mx, int32_t my, const vp8_block& info, int16_t* coefficients );

	void vp8_picture_make ( vp8_picture& into, int32_t width, int32_t height );

	bool vp8_decode ( const uint8_t* data, int64_t size, vp8_picture& out );

	void vp8_to_rgba ( const vp8_picture& from, uint8_t* rgba );
}