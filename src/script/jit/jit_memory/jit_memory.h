#pragma once

#include "base/types/types.h"

#if defined ( __aarch64__ ) && !defined ( __APPLE__ )
extern "C" void slate_jit_flush ( void* begin, void* end );
#endif

namespace script {
	bool jit_available ( );

	uint8_t* jit_memory_take ( size_t size );

	void jit_memory_ready ( uint8_t* memory, size_t size );

	void jit_memory_give ( uint8_t* memory, size_t size );
}