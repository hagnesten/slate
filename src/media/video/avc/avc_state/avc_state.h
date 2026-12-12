#pragma once

#include "base/bits/bits.h"

namespace media {
	struct avc_sequence {
		bool present = false;
		int32_t profile = 0;
		int32_t level = 0;
		int32_t chroma = 1;
		int32_t depth = 8;
		int32_t chroma_depth = 8;
		bool separate = false;
		bool bypass = false;
		bool scaling = false;
		bool list_present [ 12 ] = { };
		bool list_default [ 12 ] = { };
		uint8_t lists [ 12 ] [ 64 ] = { };
		int32_t frame_bits = 4;
		int32_t order_type = 0;
		int32_t order_bits = 4;
		bool delta_zero = false;
		int32_t non_reference_offset = 0;
		int32_t field_offset = 0;
		int32_t cycle = 0;
		int32_t cycle_offsets [ 256 ] = { };
		int32_t references = 0;
		bool gaps = false;
		int32_t width_mbs = 0;
		int32_t map_height = 0;
		int32_t height_mbs = 0;
		bool frames_only = true;
		bool adaptive = false;
		bool direct8 = false;
		int32_t crop [ 4 ] = { };
		int32_t matrix = 2;
		bool full_range = false;
		int32_t reorder = -1;
	};

	struct avc_picture_set {
		bool present = false;
		int32_t sequence = 0;
		bool cabac = false;
		bool bottom_order = false;
		int32_t groups = 1;
		int32_t group_type = 0;
		int32_t run_lengths [ 8 ] = { };
		int32_t top_left [ 8 ] = { };
		int32_t bottom_right [ 8 ] = { };
		bool group_direction = false;
		int32_t group_rate = 1;
		base::list < uint8_t > group_ids;
		int32_t references [ 2 ] = { 1, 1 };
		bool weighted = false;
		int32_t bipred = 0;
		int32_t qp = 26;
		int32_t qs = 26;
		int32_t chroma_offset [ 2 ] = { };
		bool deblock = false;
		bool constrained = false;
		bool redundant = false;
		bool transform8 = false;
		bool scaling = false;
		bool list_present [ 12 ] = { };
		bool list_default [ 12 ] = { };
		uint8_t lists [ 12 ] [ 64 ] = { };
	};

	struct avc_header {
		int32_t unit = 0;
		int32_t reference = 0;
		bool idr = false;
		int32_t first = 0;
		int32_t kind = 0;
		int32_t set = 0;
		int32_t frame_num = 0;
		bool field = false;
		bool bottom = false;
		int32_t idr_id = 0;
		int32_t order_lsb = 0;
		int32_t order_bottom = 0;
		int32_t order_delta [ 2 ] = { };
		bool spatial = false;
		int32_t active [ 2 ] = { };
		base::list < int32_t > changes [ 2 ];
		int32_t luma_denom = 0;
		int32_t chroma_denom = 0;
		int16_t weights [ 2 ] [ 32 ] [ 3 ] = { };
		int16_t offsets [ 2 ] [ 32 ] [ 3 ] = { };
		bool weighted [ 2 ] [ 32 ] [ 2 ] = { };
		bool no_output = false;
		bool long_term = false;
		bool adaptive = false;
		base::list < int32_t > operations;
		int32_t init = 0;
		int32_t qp = 26;
		int32_t filter = 0;
		int32_t alpha = 0;
		int32_t beta = 0;
		int32_t group_cycle = 0;
		bool sp = false;
		bool si = false;
		bool switching = false;
		int32_t qs = 26;
	};

	struct avc_frame {
		base::list < uint16_t > planes [ 3 ];
		int32_t width = 0;
		int32_t height = 0;
		int32_t chroma_width = 0;
		int32_t chroma_height = 0;
		int32_t frame_num = 0;
		int32_t wrap = 0;
		int32_t long_index = 0;
		int32_t order = 0;
		int32_t top = 0;
		int32_t bottom = 0;
		int32_t reference = 0;
		bool waiting = false;
		bool pending = false;
		bool idr = false;
		bool used = false;
		int32_t id = 0;
		int32_t serial = 0;
		bool mmco5 = false;
		base::list < int16_t > vectors;
		base::list < int8_t > indexes;
		base::list < int32_t > targets;
		base::list < uint8_t > intra;
		base::list < uint8_t > fields;
		bool adaptive = false;
		bool field_coded = false;
		int32_t marks [ 2 ] = { };
		int32_t present = 0;
		bool first_reference = false;
		base::list < int32_t > list_orders [ 2 ];
	};

	struct avc_block {
		int32_t slice = -1;
		int32_t kind = 0;
		bool intra = false;
		bool skip = false;
		bool field = false;
		bool wide = false;
		bool pcm = false;
		bool direct16 = false;
		bool si = false;
		int32_t qp = 0;
		int32_t chroma_qp [ 2 ] = { };
		int32_t cbp = 0;
		int32_t chroma_mode = 0;
		uint8_t counts [ 3 ] [ 16 ] = { };
		int8_t modes [ 16 ] = { };
		int16_t vectors [ 2 ] [ 16 ] [ 2 ] = { };
		int8_t refs [ 2 ] [ 4 ] = { };
		uint8_t differences [ 2 ] [ 16 ] [ 2 ] = { };
		uint64_t coded = 0;
		bool direct8 [ 4 ] = { };
	};

	struct avc_slice_record {
		int32_t filter = 0;
		int32_t alpha = 0;
		int32_t beta = 0;
		int32_t chroma_offset [ 2 ] = { };
		int32_t kind = 0;
		bool switched = false;
		base::list < int32_t > targets [ 2 ];
	};

	struct avc_residual {
		int32_t dc [ 3 ] [ 16 ] = { };
		int32_t ac [ 3 ] [ 16 ] [ 16 ] = { };
		int32_t wide [ 3 ] [ 4 ] [ 64 ] = { };
		uint16_t pcm [ 3 ] [ 256 ] = { };
		int32_t mb_type = 0;
		int32_t i16_mode = 0;
		int32_t subs [ 4 ] = { };
		int32_t refs [ 2 ] [ 4 ] = { };
		int32_t differences [ 2 ] [ 16 ] [ 2 ] = { };
		bool has_dc [ 3 ] = { };
	};

	struct avc_cabac {
		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		uint32_t range = 0;
		uint32_t offset = 0;
		uint8_t states [ 1024 ] = { };
	};

	struct avc_decoder {
		avc_sequence sequences [ 32 ];
		avc_picture_set sets [ 256 ];
		avc_header head;
		avc_header previous_head;
		bool have_previous = false;
		const avc_sequence* sequence = nullptr;
		const avc_picture_set* set = nullptr;
		base::list < avc_frame > store;
		int32_t current = -1;
		int32_t serial = 0;
		int32_t next_id = 1;
		base::list < avc_block > blocks;
		base::list < uint8_t > groups;
		base::list < avc_slice_record > slices;
		int32_t width_mbs = 0;
		int32_t height_mbs = 0;
		bool mbaff = false;
		bool field_picture = false;
		int32_t parity = 0;
		int32_t open_field = -1;
		bool second_field = false;
		bool field_known = false;
		int32_t scan = 0;
		int32_t list_count [ 2 ] = { };
		int32_t lists [ 2 ] [ 33 ] = { };
		int32_t list_parity [ 2 ] [ 33 ] = { };
		int32_t previous_order_msb = 0;
		int32_t previous_order_lsb = 0;
		int32_t previous_frame_num = 0;
		int32_t previous_offset = 0;
		int32_t previous_reference_frame_num = 0;
		bool previous_mmco5 = false;
		int32_t frame_num_offset = 0;
		int32_t max_long = -1;
		uint16_t scale4 [ 6 ] [ 6 ] [ 16 ] = { };
		uint16_t scale8 [ 6 ] [ 6 ] [ 64 ] = { };
		int32_t qp = 0;
		int32_t last_qp_delta = 0;
		avc_cabac cabac;
		avc_residual work;
		int32_t slice_index = 0;
		int32_t previous_address = -1;
		int32_t length_bytes = 4;
		bool broken = false;
		base::list < int32_t > ready;
		int32_t implicit [ 33 ] [ 33 ] [ 2 ] = { };
	};

	void avc_reset ( avc_decoder& decoder );
}