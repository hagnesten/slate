#pragma once

#include "base/types/types.h"

namespace platform {
	constexpr size_t heap_class_count = 12;

	constexpr size_t heap_smallest = 32;

	constexpr size_t heap_arena = 1 << 20;

	struct heap_head {
		size_t bytes = 0;
		size_t slot = 0;
	};

	struct heap_free {
		heap_free* next = nullptr;
	};

	extern volatile int64_t heap_count;

	extern heap_free* heap_lists [ heap_class_count ];

	extern volatile int32_t heap_lock;

	void* heap_take ( size_t bytes );

	void* heap_resize ( void* block, size_t bytes );

	void heap_give ( void* block );

	int64_t heap_live ( );
}