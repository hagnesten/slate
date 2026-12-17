#pragma once

#include "media/sound/clip/clip.h"
#include "fx/catalog/catalog.h"

namespace proof {
	float sound_tool_peak ( const float* stereo, int32_t frames, int32_t channel );

	bool sound_tool_values ( const char* name, const char* setting, float value, float values [ fx::param_room ] [ 4 ] );

	float sound_tool_band ( const char* name, const char* setting, float value, float hertz );

	bool sound_tool_effects_shape_sound ( );
}