#pragma once

#include "script/runner/runner.h"

namespace proof {
	bool jit_same ( script::language which, const char* source, int64_t steps );

	bool jit_matches_the_interpreter ( );
}