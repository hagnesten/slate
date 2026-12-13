#pragma once

#include "base/types/types.h"

namespace media {
	struct av1_symbols {
		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		uint32_t value = 0;
		uint32_t range = 0;
		int64_t max_bits = 0;
		bool adapt = true;
	};

	uint32_t av1_symbol_bits ( av1_symbols& from, int32_t count );

	void av1_symbol_start ( av1_symbols& from, const uint8_t* data, int64_t size, bool adapt );

	int32_t av1_symbol ( av1_symbols& from, uint16_t* cdf, int32_t count );

	int32_t av1_bool ( av1_symbols& from );

	int32_t av1_literal ( av1_symbols& from, int32_t count );
}