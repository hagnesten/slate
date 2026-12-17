#pragma once

#include "fx/sounds/sounds.h"

namespace fx {
	extern const sound_entry sound_tool_entries [ 4 ];

	void backwards ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void bass_treble ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void stereo_mixer ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	float tone_wave ( int32_t shape, double turns );

	void tone ( sound_memory& memory, float* stereo, int32_t frames, int32_t rate, const float values [ param_room ] [ 4 ], double time );

	void sound_tools_add ( );
}