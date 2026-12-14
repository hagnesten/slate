#pragma once

#include "base/list/list.h"

namespace script {
	struct jit_code {
		uint8_t* memory = nullptr;
		size_t size = 0;
		base::list < void* > table;
		int32_t state = 0;
	};

	struct jit_settings {
		bool on = true;
		int64_t compiled = 0;
		int64_t entered = 0;
	};

	struct jit_patch {
		int32_t at = 0;
		int32_t target = 0;
	};

	struct jit_buffer {
		base::list < uint8_t > bytes;
		base::list < jit_patch > patches;
		base::list < int32_t > places;
	};
}