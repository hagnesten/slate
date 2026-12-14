#pragma once

#include "media/sound/clip/clip.h"

namespace media {
	constexpr double beat_grid_slowest = 60.0;

	constexpr double beat_grid_fastest = 200.0;

	constexpr int32_t beat_grid_phases = 64;

	constexpr int32_t beat_grid_latency = 512;

	struct beat_onsets {
		double step = 0.0;
		base::list < float > full;
		base::list < float > low;
		base::list < float > both;
	};

	struct beat_grid {
		double tempo = 0.0;
		double beat = 0.0;
		double first = 0.0;
		int32_t bar = 4;
		int32_t downbeat = 0;
		float confidence = 0.0f;
		base::list < double > beats;
		base::list < float > strength;
	};

	struct beat_accent {
		double time = 0.0;
		int32_t beat = 0;
		int32_t sixteenth = 0;
		float low = 0.0f;
		float full = 0.0f;
		float accent = 0.0f;
	};

	void beat_onsets_find ( const sound& from, beat_onsets& out );

	void beat_onsets_flatten ( base::list < float >& values );

	float beat_onsets_at ( const base::list < float >& values, double step, double time, double reach );

	float beat_grid_score ( const base::list < float >& envelope, double period, double phase );

	void beat_grid_search ( const beat_onsets& onsets, double slowest, double fastest, double step, double& tempo, double& phase, float& score );

	void beat_grid_fit ( const beat_onsets& onsets, double& period, double& phase );

	bool beat_grid_find ( const sound& from, beat_grid& out );

	double beat_grid_time ( const beat_grid& grid, double index );

	double beat_grid_snap ( const beat_grid& grid, double time, int32_t division );

	void beat_grid_accents ( const sound& from, const beat_grid& grid, int32_t count, base::list < beat_accent >& out );
}