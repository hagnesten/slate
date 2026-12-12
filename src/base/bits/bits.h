#pragma once

#include "base/list/list.h"

namespace base {
	struct bits_in {
		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		bool failed = false;
	};

	struct bits_out {
		list < uint8_t >* out = nullptr;
		uint64_t held = 0;
		int32_t count = 0;
	};

	uint32_t bits_peek ( const bits_in& from, int32_t count );

	uint32_t bits_take ( bits_in& from, int32_t count );

	void bits_skip ( bits_in& from, int32_t count );

	void bits_put ( bits_out& into, uint32_t value, int32_t count );

	void bits_zeros ( bits_out& into, int32_t count );

	void bits_align ( bits_out& into );

	int64_t bits_written ( const bits_out& into );
}