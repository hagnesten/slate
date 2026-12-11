#include "platform/entry/entry.h"
#include "platform/syscalls/syscalls.h"
#include "shell/app/app.h"
#include "base/strings/strings.h"

#if defined ( _WIN32 )

#include <windows.h>

void platform::leave ( int32_t code ) {
	ExitProcess ( static_cast < UINT > ( code ) );
}

extern "C" void slate_begin ( long* stack ) {
	platform::arguments* given = static_cast < platform::arguments* > ( HeapAlloc ( GetProcessHeap ( ), HEAP_ZERO_MEMORY, sizeof ( platform::arguments ) ) );
	const wchar_t* line = GetCommandLineW ( );
	int32_t used = 0;

	while ( line && *line && given->count < platform::argument_room ) {
		while ( *line == L' ' || *line == L'\t' )
			line++;

		if ( !*line )
			break;

		wchar_t part [ 1024 ];
		int32_t n = 0;
		bool quoted = false;

		while ( *line && ( quoted || ( *line != L' ' && *line != L'\t' ) ) && n < 1023 ) {
			if ( *line == L'"' )
				quoted = !quoted;
			else
				part [ n++ ] = *line;

			line++;
		}

		part [ n ] = 0;

		if ( used + n * 3 + 1 >= platform::argument_bytes )
			break;

		given->items [ given->count++ ] = given->held + used;
		used += base::narrow ( part, given->held + used, platform::argument_bytes - used ) + 1;
	}

	platform::leave ( shell::run ( *given ) );
}

extern "C" void start ( ) {
	slate_begin ( nullptr );
}

#else

void platform::leave ( int32_t code ) {
	system_call ( call_exit, code );

	for ( ;; ) { }
}

extern "C" void slate_begin ( long* stack ) {
	platform::arguments* given = new platform::arguments;
	long count = stack [ 0 ];

	for ( long i = 0; i < count && given->count < platform::argument_room; i++ )
		given->items [ given->count++ ] = reinterpret_cast < const char* > ( stack [ 1 + i ] );

	platform::leave ( shell::run ( *given ) );
}

#if defined ( __x86_64__ )

__asm__ ( ".globl _start\n_start:\n\tmov %rsp, %rdi\n\tand $-16, %rsp\n\tcall slate_begin\n" );

#elif defined ( __aarch64__ )

__asm__ ( ".globl _start\n_start:\n\tmov x0, sp\n\tbl slate_begin\n" );

#endif

#endif