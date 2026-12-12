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

	constexpr int32_t listen_coarse_room = 18000;

	constexpr int32_t listen_fine_room = 60000;

	void listen_center ( base::list < float >& levels, int32_t room );

	int32_t listen_best_lag ( const base::list < float >& a, const base::list < float >& b, int32_t low, int32_t high, int32_t overlap, float& trust );

	double sound_offset ( const sound& a, const sound& b, double reach, float& trust );
}