#pragma once

#include "draw/canvas/canvas.h"
#include "host/gpu/gpu.h"

namespace draw {
	struct gpu_kernels_state {
		void* over = nullptr;
		bool built = false;
	};

	struct over_settings {
		uint32_t count = 0;
		float opacity = 1.0f;
		uint32_t spare [ 2 ] = { };
	};

	struct shade_settings {
		uint32_t count = 0;
		uint32_t spare [ 3 ] = { };
		float params [ 60 ] = { };
	};

	extern gpu_kernels_state gpu_kernels_now;

	bool gpu_shade ( void* kernel, canvas& target, const canvas* const* inputs, int32_t input_count, const float* params, int32_t param_count );

	bool gpu_passes ( void* const* kernels, int32_t count, canvas& picture, const canvas& table, const float* params, int32_t param_count );

	bool gpu_ready ( bool software );

	void gpu_forget ( );

	bool gpu_over ( canvas& target, const canvas& layer, float opacity );
}