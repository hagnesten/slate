#pragma once

#include "media/sound/clip/clip.h"

namespace media {
	struct span {
		double from = 0.0;
		double to = 0.0;
	};

	void listen_levels ( const sound& from, int32_t window, int32_t hop, base::list < float >& out );

	void speech_spans ( const sound& from, double gap, double shortest, base::list < span >& out );

	void beat_times ( const sound& from, double sensitivity, base::list < double >& out );
}