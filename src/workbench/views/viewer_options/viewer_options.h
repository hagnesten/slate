#pragma once

#include "comp/composition/composition.h"
#include "draw/surface/surface.h"

namespace workbench {
	constexpr float viewer_options_height = 30.0f;

	constexpr int32_t viewer_toggle_count = 6;

	void viewer_option_call ( const char* action, const char* key, const char* value );

	void viewer_option_flag ( const char* key, bool value );

	bool viewer_option_button ( draw::rect& strip, uint64_t id, const char* text, bool lit );

	void viewer_options ( draw::rect strip, const comp::composition& open );
}