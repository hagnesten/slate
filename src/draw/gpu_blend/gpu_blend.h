#pragma once

#include "draw/canvas/canvas.h"
#include "draw/blend/blend.h"
#include "base/writer/writer.h"

namespace draw {
	struct gpu_blend_state {
		void* kernels [ blend_count ] = { };
		bool failed [ blend_count ] = { };
	};

	extern gpu_blend_state gpu_blend_now;

	void blend_channel_source ( blend_mode mode, base::writer& out );

	void blend_source ( blend_mode mode, base::writer& out );

	void blend_body ( blend_mode mode, base::writer& out );

	void* gpu_blend_kernel ( blend_mode mode );

	void gpu_blend_forget ( );

	bool gpu_merge ( canvas& target, const canvas& layer, float opacity, blend_mode mode, uint32_t seed );
}