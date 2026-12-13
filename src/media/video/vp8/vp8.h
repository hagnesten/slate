#pragma once

#include "base/list/list.h"

namespace media {
	constexpr int32_t vp8_side_limit = 16383;

	constexpr int32_t vp8_border = 32;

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
	};

	void vp8_bools_start ( vp8_bools& into, const uint8_t* data, int64_t size );

	int32_t vp8_bool ( vp8_bools& from, int32_t prob );

	uint32_t vp8_literal ( vp8_bools& from, int32_t bits );

	int32_t vp8_delta ( vp8_bools& from, int32_t bits );

	int32_t vp8_tree ( vp8_bools& from, const int8_t* tree, const uint8_t* probs );

	bool vp8_frame_header ( vp8_decoder& into, const uint8_t* data, int64_t size );

	void vp8_quant_setup ( vp8_decoder& into );

	void vp8_macro_header ( vp8_decoder& into, int32_t mx, vp8_block& info );

	int32_t vp8_coefficients ( vp8_bools& from, const vp8_decoder& with, int32_t type, int32_t context, int32_t first, int32_t dc, int32_t ac, int16_t* out );

	bool vp8_residual ( vp8_decoder& into, vp8_bools& part, int32_t mx, vp8_block& info, int16_t* coefficients );

	void vp8_reconstruct ( vp8_decoder& into, int32_t mx, int32_t my, const vp8_block& info, int16_t* coefficients );

	void vp8_picture_make ( vp8_picture& into, int32_t width, int32_t height );

	bool vp8_decode ( const uint8_t* data, int64_t size, vp8_picture& out );

	void vp8_to_rgba ( const vp8_picture& from, uint8_t* rgba );
}