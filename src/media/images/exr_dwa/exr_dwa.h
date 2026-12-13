#pragma once

#include "media/images/exr/exr.h"

namespace media {
	constexpr int32_t exr_dwa_counts = 11;

	constexpr int32_t exr_dwa_kept = 0;

	constexpr int32_t exr_dwa_dct = 1;

	constexpr int32_t exr_dwa_runs = 2;

	constexpr int32_t exr_dwa_suffix_limit = 128;

	constexpr int32_t exr_dwa_zigzag [ 64 ] = {
		0, 1, 5, 6, 14, 15, 27, 28,
		2, 4, 7, 13, 16, 26, 29, 42,
		3, 8, 12, 17, 25, 30, 41, 43,
		9, 11, 18, 24, 31, 40, 44, 53,
		10, 19, 23, 32, 39, 45, 52, 54,
		20, 22, 33, 38, 46, 51, 55, 60,
		21, 34, 37, 47, 50, 56, 59, 61,
		35, 36, 48, 49, 57, 58, 62, 63
	};

	constexpr float exr_dwa_even [ 16 ] = {
		3.535536e-01f, 4.619398e-01f, 3.535536e-01f, 1.913422e-01f,
		3.535536e-01f, 1.913422e-01f, -3.535536e-01f, -4.619398e-01f,
		3.535536e-01f, -1.913422e-01f, -3.535536e-01f, 4.619398e-01f,
		3.535536e-01f, -4.619398e-01f, 3.535536e-01f, -1.913422e-01f
	};

	constexpr float exr_dwa_odd [ 16 ] = {
		4.903927e-01f, 4.157349e-01f, 2.777855e-01f, 9.754573e-02f,
		4.157349e-01f, -9.754573e-02f, -4.903927e-01f, -2.777855e-01f,
		2.777855e-01f, -4.903927e-01f, 9.754573e-02f, 4.157349e-01f,
		9.754573e-02f, -2.777855e-01f, 4.157349e-01f, -4.903927e-01f
	};

	constexpr const char* exr_dwa_legacy_names [ 11 ] = { "r", "red", "g", "grn", "green", "b", "blu", "blue", "y", "by", "ry" };

	constexpr int32_t exr_dwa_legacy_sets [ 11 ] = { 0, 0, 1, 1, 1, 2, 2, 2, -1, -1, -1 };

	struct exr_dwa_rule {
		char suffix [ exr_dwa_suffix_limit + 1 ] = { };
		int32_t scheme = exr_dwa_kept;
		int32_t kind = 1;
		int32_t set = -1;
		bool any_case = false;
	};

	struct exr_dwa_group {
		const char* prefix = nullptr;
		int32_t length = 0;
		int32_t slots [ 3 ] = { -1, -1, -1 };
	};

	struct exr_dwa_coder {
		const uint16_t* ac = nullptr;
		const uint16_t* ac_end = nullptr;
		const uint16_t* dc = nullptr;
		const uint16_t* dc_end = nullptr;
		const uint16_t* to_linear = nullptr;
	};

	uint16_t exr_dwa_half ( float value );

	uint16_t exr_dwa_linear ( uint16_t half );

	void exr_dwa_table ( base::list < uint16_t >& out );

	bool exr_dwa_rules ( const uint8_t* data, int32_t size, base::list < exr_dwa_rule >& rules );

	void exr_dwa_legacy ( base::list < exr_dwa_rule >& rules );

	const char* exr_dwa_suffix ( const char* name );

	bool exr_dwa_match ( const exr_dwa_rule& rule, const char* suffix, int32_t kind );

	bool exr_dwa_block ( exr_dwa_coder& coder, uint16_t* zig, int32_t& last );

	void exr_dwa_inverse ( float* data );

	bool exr_dwa_decode ( exr_dwa_coder& coder, const int32_t* slots, int32_t count, const exr_reader& from, int32_t width, int32_t rows, bool lut, base::list < base::list < uint8_t > >& planes );

	bool exr_unpack_dwa ( const uint8_t* data, int32_t size, const exr_reader& from, int32_t width, int32_t rows, base::list < uint8_t >& out );
}