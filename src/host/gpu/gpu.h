#pragma once

#include "base/list/list.h"

namespace host {
	struct gpu_state {
		void* library = nullptr;
		void* device = nullptr;
		void* context = nullptr;
		bool tried = false;
		bool ready = false;
		bool software = false;
		int32_t failures = 0;
	};

	struct gpu_buffer {
		void* buffer = nullptr;
		void* view = nullptr;
		void* access = nullptr;
		int32_t bytes = 0;
		int32_t stride = 0;
		bool writable = false;
		bool constants = false;
	};

	struct gpu_pool {
		base::list < gpu_buffer > spares;
		void* staging = nullptr;
		int32_t staging_bytes = 0;
	};

	extern gpu_pool gpu_pool_now;

	bool gpu_reuse ( gpu_buffer& out, const void* data, int32_t bytes, int32_t stride, bool writable, bool constants );

	void gpu_drain ( );

	extern gpu_state gpu_now;

	void** gpu_table ( void* object );

	void gpu_release ( void* object );

	bool gpu_open ( bool software );

	void gpu_close ( );

	void* gpu_kernel ( const uint8_t* code, int32_t size );

	bool gpu_make ( gpu_buffer& out, const void* data, int32_t count, int32_t stride, bool writable );

	bool gpu_constants ( gpu_buffer& out, const void* data, int32_t bytes );

	void gpu_free ( gpu_buffer& which );

	bool gpu_run ( void* kernel, gpu_buffer& constants, gpu_buffer* reads, int32_t read_count, gpu_buffer& target, int32_t groups );

	bool gpu_fetch ( const gpu_buffer& from, void* out, int32_t bytes );

	bool gpu_copy ( gpu_buffer& to, const gpu_buffer& from );
}