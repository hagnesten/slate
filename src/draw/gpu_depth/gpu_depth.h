#pragma once

#include "draw/canvas/canvas.h"

namespace draw {
	struct depth_view {
		float pivot [ 3 ] = { };
		float center [ 2 ] = { };
		float across [ 3 ] = { };
		float down [ 3 ] = { };
		float facing [ 3 ] = { };
		float eye [ 3 ] = { };
		float reach = 0.0f;
		float focal = 1.0f;
		bool lamp = false;
		float lamp_at [ 3 ] = { };
		float lamp_tint [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float lamp_power = 1.0f;
		float lamp_floor = 0.2f;
	};

	struct gpu_depth_state {
		void* kernel = nullptr;
		bool failed = false;
	};

	extern gpu_depth_state gpu_depth_now;

	extern const char* const depth_shade;

	void gpu_depth_forget ( );

	bool gpu_depth ( canvas& picture, const depth_view& view );
}