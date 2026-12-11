#pragma once

#include "base/types/types.h"

namespace proof {
	struct entry {
		const char* name = nullptr;
		bool ( *run ) ( ) = nullptr;
	};

	extern const entry entries [ ];

	extern const int32_t entry_count;

	int32_t run_all ( const char* only );
}