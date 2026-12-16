#pragma once

#include "base/list/list.h"

namespace media {
	constexpr int32_t deflate_window = 32768;

	constexpr int32_t deflate_hash_size = 32768;

	constexpr int32_t deflate_chain = 48;

	struct bit_writer {
		base::list < uint8_t >* out = nullptr;
		uint32_t held = 0;
		int32_t count = 0;
	};

	struct bit_reader {
		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		uint32_t held = 0;
		int32_t count = 0;
		bool failed = false;
	};

	struct huffman {
		uint16_t counts [ 16 ] = { };
		uint16_t symbols [ 288 ] = { };
		uint16_t quick [ 1024 ] = { };
	};

	constexpr int32_t huffman_quick_bits = 10;

	extern const uint16_t deflate_length_base [ 29 ];

	extern const uint8_t deflate_length_extra [ 29 ];

	extern const uint16_t deflate_distance_base [ 30 ];

	extern const uint8_t deflate_distance_extra [ 30 ];

	void bits_put ( bit_writer& w, uint32_t value, int32_t count );

	void bits_code ( bit_writer& w, uint32_t code, int32_t count );

	void bits_flush ( bit_writer& w );

	uint32_t bits_take ( bit_reader& r, int32_t count );

	void deflate_literal ( bit_writer& w, int32_t value );

	void deflate_match ( bit_writer& w, int32_t length, int32_t distance );

	void deflate ( const uint8_t* data, int64_t size, base::list < uint8_t >& out );

	void huffman_build ( huffman& table, const uint8_t* lengths, int32_t count );

	int32_t huffman_take ( bit_reader& r, const huffman& table );

	bool inflate ( const uint8_t* data, int64_t size, base::list < uint8_t >& out );

	uint32_t adler32 ( const uint8_t* data, int64_t size );

	uint32_t crc32 ( const uint8_t* data, int64_t size, uint32_t start = 0 );

	void zlib_pack ( const uint8_t* data, int64_t size, base::list < uint8_t >& out );

	bool zlib_unpack ( const uint8_t* data, int64_t size, base::list < uint8_t >& out );
}