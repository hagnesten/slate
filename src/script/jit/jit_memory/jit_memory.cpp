#include "script/jit/jit_memory/jit_memory.h"
#include "host/win32/win32.h"
#include "host/syscalls/syscalls.h"

bool script::jit_available ( ) {
#if defined ( __x86_64__ ) || defined ( _M_X64 )
	return true;
#else
	return false;
#endif
}

uint8_t* script::jit_memory_take ( size_t size ) {
	if ( !jit_available ( ) || size == 0 )
		return nullptr;

#if defined ( _WIN32 )
	return static_cast < uint8_t* > ( VirtualAlloc ( nullptr, size, 0x3000, 0x40 ) );
#else
	long made = host::system_call ( host::call_map, 0, static_cast < long > ( size ), 7, 0x22, -1, 0 );

	if ( made < 0 && made > -4096 )
		return nullptr;

	return reinterpret_cast < uint8_t* > ( made );
#endif
}

void script::jit_memory_ready ( uint8_t* memory, size_t size ) {
#if defined ( _WIN32 )
	FlushInstructionCache ( GetCurrentProcess ( ), memory, size );
#else
	( void ) memory;
	( void ) size;
#endif
}

void script::jit_memory_give ( uint8_t* memory, size_t size ) {
	if ( !memory )
		return;

#if defined ( _WIN32 )
	( void ) size;
	VirtualFree ( memory, 0, 0x8000 );
#else
	host::system_call ( host::call_unmap, reinterpret_cast < long > ( memory ), static_cast < long > ( size ) );
#endif
}