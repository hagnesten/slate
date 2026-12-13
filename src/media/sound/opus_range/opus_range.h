#pragma once

#include "base/types/types.h"

namespace media {
	constexpr int32_t opus_bit_resolution = 3;

	struct opus_range {
		const uint8_t* data = nullptr;
		uint32_t storage = 0;
		uint32_t offset = 0;
		uint32_t end_offset = 0;
		uint32_t end_window = 0;
		int32_t end_bits = 0;
		int32_t total_bits = 0;
		uint32_t range = 0;
		uint32_t value = 0;
		uint32_t ext = 0;
		int32_t remainder = 0;
		bool error = false;
	};

	int32_t opus_log2 ( uint32_t value );

	int32_t opus_range_byte ( opus_range& from );

	void opus_range_normalize ( opus_range& from );

	void opus_range_start ( opus_range& into, const uint8_t* data, uint32_t size );

	uint32_t opus_range_decode ( opus_range& from, uint32_t total );

	uint32_t opus_range_decode_bin ( opus_range& from, int32_t bits );

	void opus_range_update ( opus_range& from, uint32_t low, uint32_t high, uint32_t total );

	int32_t opus_range_bit ( opus_range& from, int32_t log_probability );

	int32_t opus_range_icdf ( opus_range& from, const uint8_t* icdf, int32_t total_bits );

	uint32_t opus_range_uint ( opus_range& from, uint32_t total );

	uint32_t opus_range_bits ( opus_range& from, int32_t count );

	int32_t opus_range_tell ( const opus_range& from );

	uint32_t opus_range_tell_frac ( const opus_range& from );
}