#pragma once

#include "base/types/types.h"

extern "C" void* memcpy ( void* to, const void* from, size_t count );

extern "C" void* memmove ( void* to, const void* from, size_t count );

extern "C" void* memset ( void* to, int value, size_t count );

extern "C" int memcmp ( const void* a, const void* b, size_t count );

inline void* operator new ( size_t, void* place ) noexcept { return place; }

namespace base {
	void* allocate ( size_t bytes );

	void* reallocate ( void* block, size_t bytes );

	void release ( void* block );

	void copy ( void* to, const void* from, size_t bytes );

	void fill ( void* to, uint8_t value, size_t bytes );

	bool same ( const void* a, const void* b, size_t bytes );

	int64_t live_blocks ( );
}