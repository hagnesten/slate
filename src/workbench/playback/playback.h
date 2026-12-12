#pragma once

#include "base/types/types.h"

namespace workbench {
	struct playback_state {
		bool playing = false;
		double last = 0.0;
	};

	extern playback_state playback_now;

	void playback_set ( bool playing );

	bool playback_step ( double now );
}