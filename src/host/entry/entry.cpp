#include "host/entry/entry.h"
#include "host/syscalls/syscalls.h"
#include "host/environment/environment.h"
#include "studio/app/app.h"
#include "base/strings/strings.h"
#include "host/win32/win32.h"

#if defined ( _WIN32 )

void host::leave ( int32_t code ) {
	ExitProcess ( static_cast < uint32_t > ( code ) );
}

extern "C" void slate_begin ( long* stack ) {
	host::arguments* given = static_cast < host::arguments* > ( HeapAlloc ( GetProcessHeap ( ), win32::heap_zeroed, sizeof ( host::arguments ) ) );
	const wchar_t* line = GetCommandLineW ( );
	int32_t used = 0;

	while ( line && *line && given->count < host::argument_room ) {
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

		if ( used + n * 3 + 1 >= host::argument_bytes )
			break;

		given->items [ given->count++ ] = given->held + used;
		used += base::narrow ( part, given->held + used, host::argument_bytes - used ) + 1;
	}

	host::leave ( studio::run ( *given ) );
}

extern "C" void start ( ) {
	slate_begin ( nullptr );
}

#else

void host::leave ( int32_t code ) {
	system_call ( call_exit, code );

	for ( ;; ) { }
}

extern "C" void slate_begin ( long* stack ) {
	host::arguments* given = new host::arguments;
	long count = stack [ 0 ];

	host::environment_list = reinterpret_cast < const char* const* > ( stack + 2 + count );

	for ( long i = 0; i < count && given->count < host::argument_room; i++ )
		given->items [ given->count++ ] = reinterpret_cast < const char* > ( stack [ 1 + i ] );

	host::leave ( studio::run ( *given ) );
}

#if defined ( __APPLE__ )

extern "C" int main ( int count, char** values, char** environment ) {
	host::arguments* given = new host::arguments;

	host::environment_list = environment;

	for ( int i = 0; i < count && given->count < host::argument_room; i++ )
		given->items [ given->count++ ] = values [ i ];

	host::leave ( studio::run ( *given ) );

	return 0;
}

#elif defined ( __x86_64__ )

__asm__ ( ".globl _start\n_start:\n\tmov %rsp, %rdi\n\tand $-16, %rsp\n\tcall slate_begin\n" );

#elif defined ( __aarch64__ )

__asm__ ( ".globl _start\n_start:\n\tmov x0, sp\n\tbl slate_begin\n" );

#endif

#endif