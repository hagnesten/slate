#pragma once

#include "draw/canvas/canvas.h"
#include "draw/path/path.h"
#include "draw/blend/blend.h"

namespace draw {
	struct gpu_mask_state {
		void* cover = nullptr;
		void* apply = nullptr;
		void* fill = nullptr;
		bool failed = false;
		int32_t applied = 0;
	};

	extern gpu_mask_state gpu_mask_now;

	extern const char* const mask_cover_shade;

	extern const char* const mask_apply_shade;

	extern const char* const fill_shade;

	void gpu_edges ( const outline& shape, canvas& edges, int32_t& count, float* box );

	void gpu_mask_forget ( );

	bool gpu_mask_built ( );

	bool gpu_mask_cover ( canvas& total, const outline& shape, int32_t mode, float strength, bool inverted );

	bool gpu_mask_apply ( canvas& picture, const canvas& total );

	bool gpu_cover_fill ( canvas& target, const outline& shape, const float* encoded_rgba, float opacity, blend_mode mode, uint32_t seed );
}