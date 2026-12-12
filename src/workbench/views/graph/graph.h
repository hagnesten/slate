#pragma once

#include "draw/surface/surface.h"
#include "comp/composition/composition.h"

namespace workbench {
	constexpr int32_t graph_curves = 6;

	struct graph_state {
		bool on = false;
		uint64_t drag = 0;
		bool marked = false;
		float low = 0.0f;
		float high = 1.0f;
	};

	extern graph_state graph_now;

	extern const uint32_t graph_tints [ graph_curves ];

	void graph_range ( const comp::composition& in, const comp::layer& on, const comp::property& which, float& low, float& high );

	float graph_y ( draw::rect plot, float value, float low, float high );

	void graph_view ( comp::composition& in, draw::rect names, draw::rect body, float pixels_per_second );
}