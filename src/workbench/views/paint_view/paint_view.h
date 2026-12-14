#pragma once

#include "draw/surface/surface.h"
#include "comp/composition/composition.h"
#include "base/text/text.h"

namespace workbench {
	struct paint_state {
		int32_t tool = 0;
		base::text color;
		float size = 20.0f;
		float hardness = 80.0f;
		float opacity = 100.0f;
		int32_t duration = 0;
		float write_on = 1.0f;
		float clone_x = -40.0f;
		float clone_y = 0.0f;
		bool painting = false;
		uint64_t layer = 0;
		base::list < float > points;
		base::list < float > spots;
		float scroll = 0.0f;
	};

	constexpr int32_t paint_tool_count = 3;

	constexpr int32_t paint_duration_count = 3;

	extern const char* const paint_tool_names [ paint_tool_count ];

	extern const char* const paint_duration_names [ paint_duration_count ];

	extern paint_state paint_now;

	const char* paint_color ( );

	comp::layer* paint_target ( comp::composition& open );

	void paint_commit ( comp::composition& open );

	void paint_brush ( draw::rect canvas, comp::composition& open );

	void paint_preview ( );

	void paint_stepper ( draw::rect& area, const char* name, float& value, float least, float most, float step, const char* unit, uint64_t id );

	void paint_choices ( draw::rect& area, const char* const* labels, int32_t count, int32_t& chosen, uint64_t id );

	void paint_view ( draw::rect area );
}