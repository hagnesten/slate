#pragma once

#include "base/list/list.h"

namespace media {
	constexpr int32_t exr_block_lines = 16;

	constexpr int32_t exr_side_limit = 32768;

	constexpr int32_t exr_piz_lines = 32;

	constexpr int32_t exr_piz_symbol_count = 65537;

	constexpr int32_t exr_piz_longest = 58;

	constexpr int32_t exr_dwaa_lines = 32;

	constexpr int32_t exr_dwab_lines = 256;

	struct exr_channel {
		int32_t kind = 1;
		int32_t slot = -1;
		bool linear = false;
		char name [ 256 ] = { };
	};

	struct exr_reader {
		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		bool failed = false;
		int32_t left = 0;
		int32_t top = 0;
		int32_t right = -1;
		int32_t bottom = -1;
		int32_t packing = 0;
		bool tiled = false;
		int32_t tile_w = 0;
		int32_t tile_h = 0;
		base::list < exr_channel > channels;
		base::list < uint16_t > to_linear;
	};

	bool exr_is ( const uint8_t* data, int64_t size );

	float exr_half_to_float ( uint16_t half );

	uint16_t exr_float_to_half ( float value );

	uint32_t exr_number ( exr_reader& from, int32_t bytes );

	void exr_text ( exr_reader& from, char* out, int32_t room );

	void exr_channels ( exr_reader& from, int64_t end );

	void exr_filter ( const uint8_t* raw, int32_t size, base::list < uint8_t >& out );

	void exr_unfilter ( const uint8_t* packed, int32_t size, base::list < uint8_t >& out );

	bool exr_unpack_runs ( const uint8_t* data, int32_t size, base::list < uint8_t >& out, int32_t wanted );

	bool exr_piz_symbols ( const uint8_t* data, int32_t size, base::list < uint16_t >& out, int32_t wanted );

	void exr_wave_pair ( bool narrow, uint16_t low, uint16_t high, uint16_t& first, uint16_t& second );

	void exr_wave_back ( uint16_t* in, int32_t across, int32_t step, int32_t down, int32_t row, uint16_t top );

	bool exr_unpack_piz ( const uint8_t* data, int32_t size, const exr_reader& from, int32_t width, int32_t rows, base::list < uint8_t >& out );

	int32_t exr_lines ( int32_t packing );

	bool exr_unpack_pxr24 ( const uint8_t* data, int32_t size, const exr_reader& from, int32_t width, int32_t rows, base::list < uint8_t >& out );

	void exr_b44_block ( const uint8_t* in, bool flat, uint16_t* out );

	bool exr_unpack_b44 ( const uint8_t* data, int32_t size, const exr_reader& from, int32_t width, int32_t rows, base::list < uint8_t >& out );

	bool exr_block ( const exr_reader& from, const uint8_t*& raw, int32_t packed, int32_t width, int32_t rows, base::list < uint8_t >& opened, base::list < uint8_t >& plain );

	void exr_place ( const exr_reader& from, const uint8_t* raw, int32_t width, int32_t rows, int32_t x0, int32_t y0, int32_t image_width, base::list < float >& rgba );

	void exr_put ( base::list < uint8_t >& out, uint32_t value, int32_t bytes );

	void exr_put_text ( base::list < uint8_t >& out, const char* text );

	void exr_put_real ( base::list < uint8_t >& out, float value );

	void exr_put_field ( base::list < uint8_t >& out, const char* name, const char* kind, int32_t bytes );

	bool exr_read ( const uint8_t* data, int64_t size, int32_t& width, int32_t& height, base::list < float >& rgba );

	bool exr_write ( const float* rgba, int32_t width, int32_t height, bool full, base::list < uint8_t >& out );
}