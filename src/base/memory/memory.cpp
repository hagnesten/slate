#include "base/memory/memory.h"
#include "host/heap/heap.h"

extern "C" int _fltused = 1;

#if !defined ( __APPLE__ )

extern "C" void* __dso_handle = nullptr;

#endif

extern "C" int atexit ( void ( * ) ( ) ) {
	return 0;
}

extern "C" int __cxa_atexit ( void ( * ) ( void* ), void*, void* ) {
	return 0;
}

extern "C" __attribute__ ( ( no_builtin ) ) void* memcpy ( void* to, const void* from, size_t count ) {
	uint8_t* out = reinterpret_cast < uint8_t* > ( to );
	const uint8_t* in = reinterpret_cast < const uint8_t* > ( from );

	for ( size_t i = 0; i < count; i++ )
		out [ i ] = in [ i ];

	return to;
}

extern "C" __attribute__ ( ( no_builtin ) ) void* memmove ( void* to, const void* from, size_t count ) {
	uint8_t* out = reinterpret_cast < uint8_t* > ( to );
	const uint8_t* in = reinterpret_cast < const uint8_t* > ( from );

	if ( out < in ) {
		for ( size_t i = 0; i < count; i++ )
			out [ i ] = in [ i ];
	} else {
		for ( size_t i = count; i > 0; i-- )
			out [ i - 1 ] = in [ i - 1 ];
	}

	return to;
}

extern "C" __attribute__ ( ( no_builtin ) ) void* memset ( void* to, int value, size_t count ) {
	uint8_t* out = reinterpret_cast < uint8_t* > ( to );

	for ( size_t i = 0; i < count; i++ )
		out [ i ] = static_cast < uint8_t > ( value );

	return to;
}

extern "C" __attribute__ ( ( no_builtin ) ) int memcmp ( const void* a, const void* b, size_t count ) {
	const uint8_t* x = reinterpret_cast < const uint8_t* > ( a );
	const uint8_t* y = reinterpret_cast < const uint8_t* > ( b );

	for ( size_t i = 0; i < count; i++ )
		if ( x [ i ] != y [ i ] )
			return x [ i ] < y [ i ] ? -1 : 1;

	return 0;
}

void* operator new ( size_t bytes ) { return base::allocate ( bytes ); }

void* operator new [ ] ( size_t bytes ) { return base::allocate ( bytes ); }

void operator delete ( void* block ) noexcept { base::release ( block ); }

void operator delete [ ] ( void* block ) noexcept { base::release ( block ); }

void operator delete ( void* block, size_t ) noexcept { base::release ( block ); }

void operator delete [ ] ( void* block, size_t ) noexcept { base::release ( block ); }

void* base::allocate ( size_t bytes ) {
	return host::heap_take ( bytes ? bytes : 1 );
}

void* base::reallocate ( void* block, size_t bytes ) {
	return host::heap_resize ( block, bytes ? bytes : 1 );
}

void base::release ( void* block ) {
	if ( block )
		host::heap_give ( block );
}

void base::copy ( void* to, const void* from, size_t bytes ) {
	memmove ( to, from, bytes );
}

void base::fill ( void* to, uint8_t value, size_t bytes ) {
	memset ( to, value, bytes );
}

bool base::same ( const void* a, const void* b, size_t bytes ) {
	return memcmp ( a, b, bytes ) == 0;
}

int64_t base::live_blocks ( ) {
	return host::heap_live ( );
}