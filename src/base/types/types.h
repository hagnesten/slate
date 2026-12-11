#pragma once

#include <stdint.h>
#include <stddef.h>

namespace base {
	constexpr int32_t no_index = -1;

	struct span {
		const uint8_t* data = nullptr;
		int64_t size = 0;
	};
}