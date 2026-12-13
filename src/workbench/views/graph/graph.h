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
		bool speed = false;
	};

	extern graph_state graph_now;

	extern const uint32_t graph_tints [ graph_curves ];

	void graph_range ( const comp::composition& in, const comp::layer& on, const comp::property& which, float& low, float& high );

	float graph_y ( draw::rect plot, float value, float low, float high );

	float graph_speed ( const comp::composition& in, const comp::layer& on, const comp::property& which, double time );

	float graph_even ( const comp::property& which, int32_t from );

	void graph_handles ( comp::composition& in, comp::layer& on, comp::property& which, int32_t index, draw::rect plot, float high, float pixels_per_second, draw::color tint );

	void graph_switch ( draw::rect names );

	void graph_view ( comp::composition& in, draw::rect names, draw::rect body, float pixels_per_second );
}