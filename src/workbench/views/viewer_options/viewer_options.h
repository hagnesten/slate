#pragma once

#include "comp/composition/composition.h"
#include "draw/surface/surface.h"

namespace workbench {
	constexpr float viewer_options_height = 30.0f;

	constexpr int32_t viewer_toggle_count = 7;

	struct viewer_strip {
		float left = 0.0f;
		float right = 0.0f;
		float x = 0.0f;
		float y = 0.0f;
		float row = 0.0f;
		int32_t rows = 1;
		bool drawing = false;
		bool tight = false;
	};

	void viewer_option_call ( const char* action, const char* key, const char* value );

	void viewer_option_number ( const char* action, const char* key, double value );

	void viewer_option_flag ( const char* key, bool value );

	draw::rect viewer_option_cell ( viewer_strip& strip, float wide, float gap );

	bool viewer_option_button ( viewer_strip& strip, uint64_t id, const char* text, bool lit );

	int32_t viewer_options_rows ( float width );

	void viewer_options ( draw::rect strip, const comp::composition& open );

	int32_t viewer_options_lay ( draw::rect area, bool drawing );
}