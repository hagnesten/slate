#pragma once

#include "base/types/types.h"

namespace platform {
	struct clock_spec {
		int64_t seconds = 0;
		int64_t nanos = 0;
	};

	double seconds_now ( );

	void sleep_for ( double seconds );
}