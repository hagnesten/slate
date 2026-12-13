#pragma once

#include "base/types/types.h"

#if defined ( __APPLE__ )

namespace host {
	struct metal_size {
		uint64_t width;
		uint64_t height;
		uint64_t depth;
	};

	struct metal_buffer {
		uint32_t kind = 0x4d544255u;
		void* buffer = nullptr;
		void* contents = nullptr;
		int32_t bytes = 0;
	};

	struct metal_kernel {
		uint32_t kind = 0x4d544b4eu;
		void* pipeline = nullptr;
		uint32_t group = 64;
	};

	struct metal_state {
		void* device = nullptr;
		void* queue = nullptr;
	};

	extern metal_state metal_now;

	bool metal_open ( );

	void metal_close ( );

	void metal_release ( void* object );

	void* metal_kernel_make ( const char* source, uint32_t group );

	bool metal_buffer_make ( metal_buffer*& out, const void* data, int32_t bytes );

	bool metal_run ( metal_kernel* kernel, metal_buffer* constants, metal_buffer* const* reads, int32_t read_count, metal_buffer* target, int32_t groups );
}

extern "C" {
	__attribute__ ( ( weak_import ) ) void* MTLCreateSystemDefaultDevice ( );
}

#endif