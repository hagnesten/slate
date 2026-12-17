#pragma once

#include "media/video/avc_encode/avc_arith/avc_arith.h"
#include "media/images/png/png.h"

namespace media {
	struct avc_encoder {
		int32_t width = 0;
		int32_t height = 0;
		int32_t width_mbs = 0;
		int32_t height_mbs = 0;
		int32_t quality = 80;
		int32_t qp = 26;
		int32_t level = 40;
		int32_t references = 2;
		int32_t key_interval = 120;
		int32_t made = 0;
		int32_t since_key = 0;
		int32_t frame_num = 0;
		int32_t idr_id = 0;
		int32_t lambda = 4;
		int32_t range = 32;
		base::list < uint8_t > sequence;
		base::list < uint8_t > set;
		base::list < uint8_t > planes [ 3 ];
		base::list < avc_decoder > machine;
		bool last_key = true;
		bool bframes = false;
		int32_t pushed = 0;
		int32_t key_display = 0;
		bool holding = false;
		picture held;
	};

	struct avc_load_job {
		avc_encoder* encoder = nullptr;
		const picture* from = nullptr;
		int32_t width = 0;
		int32_t last_x = 0;
		int32_t last_y = 0;
	};

	struct avc_source {
		int32_t luma [ 256 ] = { };
		int32_t chroma [ 2 ] [ 64 ] = { };
	};

	struct avc_plan {
		int32_t kind = 0;
		int32_t i16_mode = 2;
		int32_t chroma_mode = 0;
		int32_t modes [ 16 ] = { };
		int32_t levels [ 16 ] [ 16 ] = { };
		int32_t reference = 0;
		int32_t mx = 0;
		int32_t my = 0;
		int32_t cost = 0;
		int32_t shape = 0;
		int32_t parts = 1;
		int32_t part_mv [ 4 ] [ 2 ] = { };
		int32_t part_mvd [ 4 ] [ 2 ] = { };
		int32_t subs [ 4 ] = { };
		int32_t sub_mv [ 4 ] [ 4 ] [ 2 ] = { };
		int32_t sub_mvd [ 4 ] [ 4 ] [ 2 ] = { };
		int32_t modes8 [ 4 ] = { };
		int32_t wide_levels [ 4 ] [ 64 ] = { };
		int32_t b_type = 0;
		int32_t list_mv [ 2 ] [ 2 ] = { };
		int32_t list_mvd [ 2 ] [ 2 ] = { };
	};

	struct avc_access {
		base::list < uint8_t > bytes;
		int32_t display = 0;
		bool key = false;
	};

	constexpr int32_t avc_shape_parts [ 4 ] = { 1, 2, 2, 4 };

	constexpr int32_t avc_shape_areas [ 4 ] [ 4 ] [ 4 ] = {
		{ { 0, 0, 4, 4 } },
		{ { 0, 0, 4, 2 }, { 0, 2, 4, 2 } },
		{ { 0, 0, 2, 4 }, { 2, 0, 2, 4 } },
		{ { 0, 0, 2, 2 }, { 2, 0, 2, 2 }, { 0, 2, 2, 2 }, { 2, 2, 2, 2 } }
	};

	constexpr int32_t avc_shape_bits [ 4 ] = { 1, 4, 4, 9 };

	constexpr int32_t avc_sub_parts [ 4 ] = { 1, 2, 2, 4 };

	constexpr int32_t avc_sub_areas [ 4 ] [ 4 ] [ 4 ] = {
		{ { 0, 0, 2, 2 } },
		{ { 0, 0, 2, 1 }, { 0, 1, 2, 1 } },
		{ { 0, 0, 1, 2 }, { 1, 0, 1, 2 } },
		{ { 0, 0, 1, 1 }, { 1, 0, 1, 1 }, { 0, 1, 1, 1 }, { 1, 1, 1, 1 } }
	};

	constexpr int32_t avc_sub_bits [ 4 ] = { 1, 8, 8, 16 };

	void avc_put_ue ( base::bits_out& out, uint32_t value );

	void avc_put_se ( base::bits_out& out, int32_t value );

	void avc_trailing ( base::bits_out& out );

	void avc_escape ( const base::list < uint8_t >& rbsp, uint8_t head, base::list < uint8_t >& out );

	void avc_write_sequence ( const avc_encoder& encoder, base::list < uint8_t >& rbsp );

	void avc_write_set ( const avc_encoder& encoder, base::list < uint8_t >& rbsp );

	bool avc_prefers_wide ( const int32_t* source, const int32_t* prediction );

	void avc_encode_begin ( avc_encoder& encoder, int32_t width, int32_t height, int32_t quality );

	void avc_encode_open ( avc_encoder& encoder, int32_t width, int32_t height, int32_t quality, bool bframes );

	void avc_encode_setup ( const avc_encoder& encoder, base::list < uint8_t >& out );

	void avc_load ( avc_encoder& encoder, const picture& from );

	void avc_load_rows ( void* context, int32_t first, int32_t last );

	void avc_hold ( avc_encoder& encoder, const picture& from );

	void avc_gather_source ( const avc_encoder& encoder, int32_t address, avc_source& source );

	void avc_wipe ( avc_residual& work );

	void avc_reset_block ( avc_decoder& decoder, int32_t address, avc_residual& work );

	int32_t avc_intra16_cost ( avc_decoder& decoder, int32_t address, const avc_source& source, int32_t lambda, int32_t& mode );

	int32_t avc_intra4_cost ( avc_decoder& decoder, int32_t address, const avc_source& source, int32_t qp, int32_t lambda, avc_plan& plan );

	int32_t avc_intra8_cost ( avc_decoder& decoder, int32_t address, const avc_source& source, int32_t qp, int32_t lambda, avc_plan& plan );

	int32_t avc_chroma_choice ( avc_decoder& decoder, int32_t address, const avc_source& source );

	void avc_luma_levels ( const int32_t* source, const int32_t* prediction, int32_t qp, bool intra, int32_t levels [ 16 ] [ 16 ] );

	int32_t avc_chroma_levels ( avc_decoder& decoder, int32_t address, const avc_source& source, const int32_t prediction [ 2 ] [ 64 ], bool intra, avc_residual& work );

	bool avc_inter_whole ( avc_decoder& decoder, int32_t address, int32_t* luma, int32_t chroma [ 2 ] [ 64 ] );

	void avc_inter_samples ( avc_decoder& decoder, int32_t address, int32_t* luma, int32_t chroma [ 2 ] [ 64 ] );

	bool avc_skip_fits ( avc_decoder& decoder, int32_t address, const avc_source& source, int32_t qp, avc_residual& work, int32_t* luma, int32_t chroma [ 2 ] [ 64 ] );

	bool avc_emit_levels ( avc_arith& engine, avc_decoder& decoder, int32_t address, int32_t category, int32_t component, int32_t x, int32_t y, int32_t start, int32_t end, const int32_t* levels );

	int32_t avc_try_shape ( const avc_encoder& encoder, avc_decoder& decoder, int32_t address, const avc_source& source, int32_t shape, avc_plan& plan, avc_residual& work );

	int32_t avc_try_b_type ( const avc_encoder& encoder, avc_decoder& decoder, int32_t address, const avc_source& source, int32_t type, const avc_plan& searched, avc_plan& plan, avc_residual& work );

	void avc_place_b_type ( avc_decoder& decoder, int32_t address, const avc_plan& plan, avc_residual& work );

	int32_t avc_try_sub ( const avc_encoder& encoder, avc_decoder& decoder, int32_t address, const avc_source& source, int32_t part, int32_t sub, avc_plan& plan );

	void avc_store_sub ( avc_block& block, const avc_plan& plan, int32_t part );

	void avc_place_shape ( avc_decoder& decoder, int32_t address, const avc_plan& plan );

	void avc_emit_macroblock ( avc_arith& engine, avc_decoder& decoder, int32_t address, int32_t itype, const avc_plan& plan, const avc_residual& work );

	int32_t avc_decide_macroblock ( const avc_encoder& encoder, avc_decoder& decoder, int32_t address, avc_residual& work, avc_plan& shaped );

	void avc_encode_picture ( avc_encoder& encoder, const picture& from, int32_t kind, int32_t display, base::list < uint8_t >& out );

	void avc_encode_frame ( avc_encoder& encoder, const picture& from, base::list < uint8_t >& out );

	void avc_encode_push ( avc_encoder& encoder, const picture& from, base::list < avc_access >& units );

	void avc_encode_flush ( avc_encoder& encoder, base::list < avc_access >& units );
}