#include "script/jit/jit_memory/jit_memory.h"
#include "host/win32/win32.h"
#include "host/syscalls/syscalls.h"

#if defined ( __aarch64__ ) && !defined ( __APPLE__ )
__asm__ ( ".globl slate_jit_flush\nslate_jit_flush:\n\tmrs x3, ctr_el0\n\tmov x5, #4\n\tubfx x6, x3, #16, #4\n\tlsl x6, x5, x6\n\tsub x7, x6, #1\n\tbic x7, x0, x7\n1:\n\tdc cvau, x7\n\tadd x7, x7, x6\n\tcmp x7, x1\n\tb.lo 1b\n\tdsb ish\n\tand x4, x3, #15\n\tlsl x4, x5, x4\n\tsub x7, x4, #1\n\tbic x7, x0, x7\n2:\n\tic ivau, x7\n\tadd x7, x7, x4\n\tcmp x7, x1\n\tb.lo 2b\n\tdsb ish\n\tisb\n\tret\n" );
#endif

bool script::jit_available ( ) {
#if defined ( __x86_64__ ) || defined ( _M_X64 ) || ( defined ( __aarch64__ ) && !defined ( __APPLE__ ) && !defined ( _WIN32 ) )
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
#elif defined ( __aarch64__ ) && !defined ( __APPLE__ )
	slate_jit_flush ( memory, memory + size );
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