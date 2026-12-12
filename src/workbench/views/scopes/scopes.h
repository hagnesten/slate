#pragma once

#include "draw/surface/surface.h"
#include "draw/canvas/canvas.h"

namespace workbench {
	constexpr int32_t scope_bins = 128;

	constexpr int32_t scope_columns = 96;

	constexpr int32_t scope_levels = 48;

	struct scope_reading {
		int32_t red [ scope_bins ] = { };
		int32_t green [ scope_bins ] = { };
		int32_t blue [ scope_bins ] = { };
		int32_t wave [ scope_columns * scope_levels ] = { };
		int32_t tallest = 1;
		int32_t densest = 1;
		int32_t samples = 0;
		float average = 0.0f;
		float darkest = 0.0f;
		float brightest = 0.0f;
		float clipped = 0.0f;
		float crushed = 0.0f;
	};

	struct scopes_state {
		scope_reading reading;
		uint64_t shown = 0;
		uint64_t stamp = 0;
		double time = -1.0;
	};

	extern scopes_state scopes_now;

	void scope_measure ( const draw::canvas& frame, scope_reading& out );

	void scopes_view ( draw::rect area );
}