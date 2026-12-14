#pragma once

#include "base/types/types.h"

namespace host {
	struct clock_spec {
		int64_t seconds = 0;
		int64_t nanos = 0;
	};

	struct clock_state {
		void* timer = nullptr;
		bool tried = false;
	};

	extern clock_state clock_now;

	double seconds_now ( );

	double epoch_milliseconds ( );

	int32_t zone_minutes ( );

	void sleep_for ( double seconds );
}