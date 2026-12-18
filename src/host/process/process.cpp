#include "host/process/process.h"
#include "host/syscalls/syscalls.h"
#include "host/win32/win32.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"
#include "base/memory/memory.h"

#if defined ( _WIN32 )

bool host::process_available ( ) {
	return true;
}

bool host::process_self ( base::writer& out ) {
	wchar_t wide [ 1024 ] = { };
	char name [ 2048 ] = { };

	if ( GetModuleFileNameW ( nullptr, wide, 1024 ) == 0 )
		return false;

	base::narrow ( wide, name, 2048 );
	out.add ( name );

	return true;
}

void host::process_command ( const base::list < base::text >& arguments, base::writer& line ) {
	for ( int32_t i = 0; i < arguments.count ( ); i++ ) {
		if ( i > 0 )
			line.letter ( ' ' );

		line.letter ( '"' );

		for ( const char* at = arguments [ i ].get ( ); *at; at++ ) {
			if ( *at == '"' )
				line.letter ( '\\' );

			line.letter ( *at );
		}

		line.letter ( '"' );
	}
}

bool host::process_detach ( const base::list < base::text >& arguments ) {
	base::writer line;
	win32::startup_info start;
	win32::process_information made;

	process_command ( arguments, line );

	int32_t room = line.size ( ) + 8;
	wchar_t* command = static_cast < wchar_t* > ( base::allocate ( static_cast < size_t > ( room ) * sizeof ( wchar_t ) ) );

	base::widen ( line.get ( ), command, room );

	bool fine = CreateProcessW ( nullptr, command, nullptr, nullptr, 0, 0x01000208u, nullptr, nullptr, &start, &made ) != 0;

	if ( !fine )
		fine = CreateProcessW ( nullptr, command, nullptr, nullptr, 0, 0x00000208u, nullptr, nullptr, &start, &made ) != 0;

	base::release ( command );

	if ( !fine )
		return false;

	CloseHandle ( made.thread );
	CloseHandle ( made.process );

	return true;
}

bool host::process_start ( const base::list < base::text >& arguments, child_process& into ) {
	base::writer line;
	win32::security_attributes shared;
	win32::startup_info start;
	win32::process_information made;
	void* reading = nullptr;
	void* writing = nullptr;

	into = child_process { };
	process_command ( arguments, line );

	if ( !CreatePipe ( &reading, &writing, &shared, 0 ) )
		return false;

	SetHandleInformation ( reading, 1, 0 );
	start.flags = 0x100;
	start.output = writing;
	start.error = writing;

	int32_t room = line.size ( ) + 8;
	wchar_t* command = static_cast < wchar_t* > ( base::allocate ( static_cast < size_t > ( room ) * sizeof ( wchar_t ) ) );

	base::widen ( line.get ( ), command, room );

	bool fine = CreateProcessW ( nullptr, command, nullptr, nullptr, 1, 0x08000000u, nullptr, nullptr, &start, &made ) != 0;

	base::release ( command );
	CloseHandle ( writing );

	if ( !fine ) {
		CloseHandle ( reading );

		return false;
	}

	CloseHandle ( made.thread );
	into.process = reinterpret_cast < intptr_t > ( made.process );
	into.output = reinterpret_cast < intptr_t > ( reading );
	into.running = true;

	return true;
}

void host::process_lines ( child_process& from, base::list < base::text >& out ) {
	char block [ 4096 ];
	void* pipe = reinterpret_cast < void* > ( from.output );

	out.clear ( );

	if ( from.output == -1 )
		return;

	for ( ;; ) {
		uint32_t waiting = 0;
		uint32_t got = 0;

		if ( !PeekNamedPipe ( pipe, nullptr, 0, nullptr, &waiting, nullptr ) || waiting == 0 )
			break;

		if ( !ReadFile ( pipe, block, waiting < sizeof ( block ) ? waiting : sizeof ( block ), &got, nullptr ) || got == 0 )
			break;

		for ( uint32_t i = 0; i < got; i++ ) {
			if ( block [ i ] == '\r' )
				continue;

			if ( block [ i ] != '\n' ) {
				from.pending.push ( block [ i ] );

				continue;
			}

			out.push ( base::text ( from.pending.data ( ), from.pending.count ( ) ) );
			from.pending.clear ( );
		}
	}
}

bool host::process_running ( child_process& from ) {
	if ( !from.running )
		return false;

	if ( WaitForSingleObject ( reinterpret_cast < void* > ( from.process ), 0 ) != 0 )
		return true;

	uint32_t code = 1;

	GetExitCodeProcess ( reinterpret_cast < void* > ( from.process ), &code );
	from.code = static_cast < int32_t > ( code );
	from.running = false;

	return false;
}

void host::process_stop ( child_process& from ) {
	if ( from.running ) {
		TerminateProcess ( reinterpret_cast < void* > ( from.process ), 1 );
		WaitForSingleObject ( reinterpret_cast < void* > ( from.process ), 5000 );
	}

	if ( from.process )
		CloseHandle ( reinterpret_cast < void* > ( from.process ) );

	if ( from.output != -1 )
		CloseHandle ( reinterpret_cast < void* > ( from.output ) );

	from = child_process { };
}

#elif defined ( __APPLE__ )

bool host::process_available ( ) {
	return false;
}

bool host::process_self ( base::writer& out ) {
	return false;
}

bool host::process_start ( const base::list < base::text >& arguments, child_process& into ) {
	return false;
}

bool host::process_detach ( const base::list < base::text >& arguments ) {
	return false;
}

void host::process_lines ( child_process& from, base::list < base::text >& out ) {
	out.clear ( );
}

bool host::process_running ( child_process& from ) {
	return false;
}

void host::process_stop ( child_process& from ) {
	from = child_process { };
}

#else

bool host::process_available ( ) {
	return true;
}

bool host::process_self ( base::writer& out ) {
	char path [ 1024 ] = { };
	long got = system_call ( call_read_link, open_at_here, reinterpret_cast < long > ( "/proc/self/exe" ), reinterpret_cast < long > ( path ), 1023 );

	if ( got <= 0 )
		return false;

	path [ got ] = 0;
	out.add ( path );

	return true;
}

bool host::process_start ( const base::list < base::text >& arguments, child_process& into ) {
	int32_t ends [ 2 ] = { -1, -1 };
	const char* given [ 64 ] = { };
	int32_t count = arguments.count ( ) < 63 ? arguments.count ( ) : 63;

	into = child_process { };

	if ( count < 1 || system_call ( call_pipe, reinterpret_cast < long > ( ends ), 02000000 ) < 0 )
		return false;

	for ( int32_t i = 0; i < count; i++ )
		given [ i ] = arguments [ i ].get ( );

	long child = system_call ( call_clone, 17, 0, 0, 0, 0 );

	if ( child == 0 ) {
		system_call ( call_duplicate, ends [ 1 ], 1, 0 );
		system_call ( call_duplicate, ends [ 1 ], 2, 0 );
		system_call ( call_execute, reinterpret_cast < long > ( given [ 0 ] ), reinterpret_cast < long > ( given ), reinterpret_cast < long > ( environment_list ) );
		system_call ( call_exit, 127 );
	}

	system_call ( call_close, ends [ 1 ] );

	if ( child < 0 ) {
		system_call ( call_close, ends [ 0 ] );

		return false;
	}

	system_call ( call_file_flags, ends [ 0 ], 4, 04000 );
	into.process = child;
	into.output = ends [ 0 ];
	into.running = true;

	return true;
}

bool host::process_detach ( const base::list < base::text >& arguments ) {
	const char* given [ 64 ] = { };
	int32_t count = arguments.count ( ) < 63 ? arguments.count ( ) : 63;
	int32_t status = 0;

	if ( count < 1 )
		return false;

	for ( int32_t i = 0; i < count; i++ )
		given [ i ] = arguments [ i ].get ( );

	long middle = system_call ( call_clone, 17, 0, 0, 0, 0 );

	if ( middle == 0 ) {
		system_call ( call_new_session );

		long quiet = system_call ( call_open_at, open_at_here, reinterpret_cast < long > ( "/dev/null" ), 2, 0 );

		if ( quiet >= 0 ) {
			system_call ( call_duplicate, quiet, 0, 0 );
			system_call ( call_duplicate, quiet, 1, 0 );
			system_call ( call_duplicate, quiet, 2, 0 );
		}

		if ( system_call ( call_clone, 17, 0, 0, 0, 0 ) == 0 ) {
			system_call ( call_execute, reinterpret_cast < long > ( given [ 0 ] ), reinterpret_cast < long > ( given ), reinterpret_cast < long > ( environment_list ) );
			system_call ( call_exit, 127 );
		}

		system_call ( call_exit, 0 );
	}

	if ( middle < 0 )
		return false;

	system_call ( call_wait_child, middle, reinterpret_cast < long > ( &status ), 0, 0 );

	return true;
}

void host::process_lines ( child_process& from, base::list < base::text >& out ) {
	char block [ 4096 ];

	out.clear ( );

	if ( from.output < 0 )
		return;

	for ( ;; ) {
		long got = system_call ( call_read, from.output, reinterpret_cast < long > ( block ), sizeof ( block ) );

		if ( got <= 0 )
			break;

		for ( long i = 0; i < got; i++ ) {
			if ( block [ i ] == '\r' )
				continue;

			if ( block [ i ] != '\n' ) {
				from.pending.push ( block [ i ] );

				continue;
			}

			out.push ( base::text ( from.pending.data ( ), from.pending.count ( ) ) );
			from.pending.clear ( );
		}
	}
}

bool host::process_running ( child_process& from ) {
	int32_t status = 0;

	if ( !from.running )
		return false;

	if ( system_call ( call_wait_child, from.process, reinterpret_cast < long > ( &status ), 1, 0 ) != from.process )
		return true;

	from.code = ( status >> 8 ) & 255;
	from.running = false;

	return false;
}

void host::process_stop ( child_process& from ) {
	int32_t status = 0;

	if ( from.running ) {
		system_call ( call_kill, from.process, 9 );
		system_call ( call_wait_child, from.process, reinterpret_cast < long > ( &status ), 0, 0 );
	}

	if ( from.output >= 0 )
		system_call ( call_close, from.output );

	from = child_process { };
}

#endif