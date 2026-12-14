#pragma once

#include "draw/surface/surface.h"
#include "draw/canvas/canvas.h"
#include "comp/project/project.h"

namespace workbench {
	struct info_reading {
		bool valid = false;
		float x = 0.0f;
		float y = 0.0f;
		float linear [ 4 ] = { };
		uint32_t pixel = 0;
		base::text layer;
	};

	struct info_state {
		bool over = false;
		float x = 0.0f;
		float y = 0.0f;
		bool pinned = false;
		float pin_x = 0.0f;
		float pin_y = 0.0f;
		uint64_t comp = 0;
		double time = -1.0;
		uint64_t stamp = 0;
		draw::canvas frame;
	};

	extern info_state info_now;

	void info_point ( draw::rect canvas, const comp::composition& open );

	bool info_read ( comp::composition& open, float x, float y, info_reading& out );

	void info_row ( draw::rect& area, const char* name, const char* value, bool strong );

	void info_view ( draw::rect area );
}