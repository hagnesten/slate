#pragma once

#include "draw/canvas/canvas.h"
#include "host/gpu/gpu.h"

namespace draw {
	struct gpu_kernels_state {
		void* over = nullptr;
		void* wash = nullptr;
		bool wash_failed = false;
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

	struct gpu_hold_state {
		const canvas* owner = nullptr;
		host::gpu_buffer buffer;
		bool on_card = false;
		bool card_newer = false;
		bool blank = false;
		float blank_value [ 4 ] = { };
		int32_t uploads = 0;
		int32_t fetches = 0;
	};

	extern gpu_kernels_state gpu_kernels_now;

	extern gpu_hold_state gpu_hold_now;

	extern gpu_hold_state gpu_layer_now;

	gpu_hold_state* gpu_hold_of ( const canvas& picture );

	void gpu_keep_layer ( const canvas& picture );

	void gpu_drop ( const canvas& picture );

	bool gpu_hold_ready ( gpu_hold_state& hold, canvas& target );

	bool gpu_lend ( const canvas& from, host::gpu_buffer& out );

	void gpu_keep ( const canvas& picture );

	bool gpu_keep_blank ( const canvas& picture, const float* value );

	bool gpu_wash ( host::gpu_buffer& target, int32_t width, int32_t height, const float* value );

	void gpu_settle ( canvas& picture );

	void gpu_let_go ( canvas& picture );

	bool gpu_target ( canvas& target, host::gpu_buffer& out, bool& held );

	bool gpu_shade ( void* kernel, canvas& target, const canvas* const* inputs, int32_t input_count, const float* params, int32_t param_count );

	bool gpu_passes ( void* const* kernels, int32_t count, canvas& picture, const canvas& table, const float* params, int32_t param_count );

	bool gpu_ready ( bool software );

	void gpu_forget ( );

	bool gpu_over ( canvas& target, const canvas& layer, float opacity );
}