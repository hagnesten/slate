#pragma once

#include "comp/composition/composition.h"

namespace workbench {
	struct playback_state {
		bool playing = false;
		double last = 0.0;
		double fed = -1.0;
		bool muted = false;
	};

	extern playback_state playback_now;

	void playback_set ( bool playing );

	void playback_feed ( const comp::composition& open );

	bool playback_step ( double now );
}