#pragma once

#include "media/images/png/png.h"
#include "media/pack/deflate/deflate.h"

namespace media {
	constexpr int32_t webp_side_limit = 16384;

	struct webp_code {
		uint16_t counts [ 16 ] = { };
		base::list < uint16_t > symbols;
		int32_t only = -1;
	};

	struct webp_group {
		webp_code codes [ 5 ];
	};

	struct webp_change {
		int32_t kind = 0;
		int32_t bits = 0;
		int32_t width = 0;
		base::list < uint32_t > data;
	};

	extern const uint8_t webp_length_order [ 19 ];

	extern const int8_t webp_near [ 120 ] [ 2 ];

	bool webp_is ( const uint8_t* data, int64_t size );

	void webp_code_build ( webp_code& code, const uint8_t* lengths, int32_t count );

	int32_t webp_code_take ( bit_reader& from, const webp_code& code );

	bool webp_code_read ( bit_reader& from, int32_t alphabet, webp_code& code );

	int32_t webp_prefix ( bit_reader& from, int32_t prefix );

	uint32_t webp_add ( uint32_t a, uint32_t b );

	uint32_t webp_average ( uint32_t a, uint32_t b );

	uint32_t webp_select ( uint32_t left, uint32_t top, uint32_t corner );

	uint32_t webp_clamp_full ( uint32_t left, uint32_t top, uint32_t corner );

	uint32_t webp_clamp_half ( uint32_t mean, uint32_t corner );

	uint32_t webp_predict ( int32_t mode, uint32_t left, uint32_t top, uint32_t corner, uint32_t right );

	bool webp_image ( bit_reader& from, int32_t width, int32_t height, bool top, base::list < uint32_t >& out );

	void webp_undo ( const webp_change& change, int32_t height, base::list < uint32_t >& pixels );

	int64_t webp_chunk_size ( const uint8_t* at );

	bool webp_named ( const uint8_t* at, const char* name );

	bool webp_stream ( bit_reader& from, int32_t width, int32_t height, base::list < uint32_t >& pixels );

	bool webp_lossless ( const uint8_t* body, int64_t bytes, picture& out );

	bool webp_alpha ( const uint8_t* body, int64_t bytes, int32_t width, int32_t height, uint8_t* alpha );

	bool webp_lossy ( const uint8_t* body, int64_t bytes, const uint8_t* alpha, int64_t alpha_bytes, picture& out );

	bool webp_frame ( const uint8_t* data, int64_t at, int64_t end, picture& out );

	bool webp_read ( const uint8_t* data, int64_t size, picture& out );

	constexpr int32_t webp_block_bits = 4;

	constexpr int32_t webp_run_limit = 4096;

	constexpr int32_t webp_run_least = 3;

	extern const uint8_t webp_tried_modes [ 6 ];

	uint32_t webp_sub ( uint32_t a, uint32_t b );

	int32_t webp_weight ( uint32_t rest );

	void webp_lengths ( const uint32_t* counts, int32_t size, int32_t limit, uint8_t* lengths );

	void webp_codes ( const uint8_t* lengths, int32_t size, uint16_t* codes );

	void webp_put_code ( bit_writer& to, const uint32_t* counts, int32_t size, uint8_t* lengths, uint16_t* codes );

	void webp_put_image ( bit_writer& to, const uint32_t* pixels, int32_t count, bool top );

	bool webp_write ( const picture& from, base::list < uint8_t >& out );
}