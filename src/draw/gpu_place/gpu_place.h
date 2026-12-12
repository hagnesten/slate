#pragma once

#include "draw/canvas/canvas.h"
#include "draw/affine/affine.h"

namespace draw {
	struct gpu_place_state {
		void* kernel = nullptr;
		bool failed = false;
	};

	extern gpu_place_state gpu_place_now;

	extern const char* const place_shade;

	void gpu_place_forget ( );

	bool gpu_place ( canvas& target, const canvas& from, const affine& place );
}