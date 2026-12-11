#pragma once

#include "base/types/types.h"

namespace platform {
	constexpr int32_t argument_room = 64;

	constexpr int32_t argument_bytes = 8192;

	struct arguments {
		const char* items [ argument_room ] = { };
		int32_t count = 0;
		char held [ argument_bytes ] = { };
	};

	void leave ( int32_t code );
}

extern "C" void slate_begin ( long* stack );