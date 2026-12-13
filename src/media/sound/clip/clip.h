#pragma once

#include "base/list/list.h"

namespace media {
	struct sound {
		int32_t rate = 48000;
		int32_t channels = 2;
		base::list < float > samples;
	};

	struct sound_level {
		float peak = 0.0f;
		float average = 0.0f;
		float peak_left = 0.0f;
		float peak_right = 0.0f;
	};

	int32_t sound_frames ( const sound& from );

	double sound_length ( const sound& from );

	void sound_stereo ( const sound& from, sound& out );

	void sound_resample ( const sound& from, int32_t rate, sound& out );

	sound_level sound_measure ( const sound& from, int32_t first, int32_t last );

	float sound_decibels ( float level );

	float sound_gain ( float decibels );

	void sound_fold ( const float* interleaved, int32_t frames, int32_t from, int32_t channels, base::list < float >& samples );
}