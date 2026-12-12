#include "host/files/files.h"
#include "host/syscalls/syscalls.h"
#include "base/strings/strings.h"
#include "base/math/math.h"
#include "host/win32/win32.h"

#if defined ( _WIN32 )

bool host::read_file ( const char* path, base::list < uint8_t >& out ) {
	wchar_t wide [ 1024 ];

	out.clear ( );
	base::widen ( path, wide, 1024 );

	win32::handle file = CreateFileW ( wide, win32::generic_read, win32::share_read, nullptr, win32::open_existing, win32::attribute_normal, nullptr );

	if ( file == win32::bad_handle ( ) )
		return false;

	int64_t size = 0;
	bool fine = GetFileSizeEx ( file, &size ) && size < 0x7FFFFFFF;

	if ( fine ) {
		out.resize ( static_cast < int32_t > ( size ) );

		int64_t at = 0;

		while ( fine && at < size ) {
			uint32_t got = 0;

			fine = ReadFile ( file, out.data ( ) + at, static_cast < uint32_t > ( base::least < int64_t > ( size - at, 1 << 24 ) ), &got, nullptr ) && got > 0;
			at += got;
		}
	}

	CloseHandle ( file );

	return fine;
}

bool host::write_file ( const char* path, const void* data, int64_t size ) {
	wchar_t wide [ 1024 ];

	base::widen ( path, wide, 1024 );

	win32::handle file = CreateFileW ( wide, win32::generic_write, 0, nullptr, win32::create_always, win32::attribute_normal, nullptr );

	if ( file == win32::bad_handle ( ) )
		return false;

	bool fine = true;
	int64_t at = 0;

	while ( fine && at < size ) {
		uint32_t put = 0;

		fine = WriteFile ( file, static_cast < const uint8_t* > ( data ) + at, static_cast < uint32_t > ( base::least < int64_t > ( size - at, 1 << 24 ) ), &put, nullptr ) && put > 0;
		at += put;
	}

	CloseHandle ( file );

	return fine;
}

bool host::file_exists ( const char* path ) {
	wchar_t wide [ 1024 ];

	base::widen ( path, wide, 1024 );

	return GetFileAttributesW ( wide ) != win32::no_attributes;
}

bool host::remove_file ( const char* path ) {
	wchar_t wide [ 1024 ];

	base::widen ( path, wide, 1024 );

	return DeleteFileW ( wide ) != 0;
}

bool host::make_folder ( const char* path ) {
	wchar_t wide [ 1024 ];

	base::widen ( path, wide, 1024 );

	return CreateDirectoryW ( wide, nullptr ) != 0 || GetLastError ( ) == win32::already_exists;
}

void host::print ( const char* text ) {
	win32::handle out = GetStdHandle ( win32::standard_output );
	uint32_t put = 0;

	if ( out && out != win32::bad_handle ( ) )
		WriteFile ( out, text, static_cast < uint32_t > ( base::length ( text ) ), &put, nullptr );
}

int64_t host::read_input ( void* out, int64_t room ) {
	win32::handle in = GetStdHandle ( win32::standard_input );
	uint32_t got = 0;

	if ( !in || in == win32::bad_handle ( ) || !ReadFile ( in, out, static_cast < uint32_t > ( room ), &got, nullptr ) )
		return 0;

	return got;
}

int64_t host::read_input_ready ( void* out, int64_t room ) {
	win32::handle in = GetStdHandle ( win32::standard_input );
	uint32_t waiting = 0;
	uint32_t got = 0;

	if ( !in || in == win32::bad_handle ( ) || !PeekNamedPipe ( in, nullptr, 0, nullptr, &waiting, nullptr ) || waiting == 0 )
		return 0;

	if ( !ReadFile ( in, out, static_cast < uint32_t > ( base::least < int64_t > ( room, waiting ) ), &got, nullptr ) )
		return 0;

	return got;
}

#else

bool host::read_file ( const char* path, base::list < uint8_t >& out ) {
	out.clear ( );

	long file = system_call ( call_open_at, open_at_here, reinterpret_cast < long > ( path ), 0, 0 );

	if ( file < 0 )
		return false;

	long size = system_call ( call_seek, file, 0, 2 );
	bool fine = size >= 0 && size < 0x7FFFFFFF;

	system_call ( call_seek, file, 0, 0 );

	if ( fine ) {
		out.resize ( static_cast < int32_t > ( size ) );

		long at = 0;

		while ( fine && at < size ) {
			long got = system_call ( call_read, file, reinterpret_cast < long > ( out.data ( ) + at ), size - at );

			fine = got > 0;
			at += fine ? got : 0;
		}
	}

	system_call ( call_close, file );

	return fine;
}

bool host::write_file ( const char* path, const void* data, int64_t size ) {
	long file = system_call ( call_open_at, open_at_here, reinterpret_cast < long > ( path ), 01101, 0644 );

	if ( file < 0 )
		return false;

	bool fine = true;
	long at = 0;

	while ( fine && at < size ) {
		long put = system_call ( call_write, file, reinterpret_cast < long > ( static_cast < const uint8_t* > ( data ) + at ), static_cast < long > ( size - at ) );

		fine = put > 0;
		at += fine ? put : 0;
	}

	system_call ( call_close, file );

	return fine;
}

bool host::file_exists ( const char* path ) {
	long file = system_call ( call_open_at, open_at_here, reinterpret_cast < long > ( path ), 0, 0 );

	if ( file < 0 )
		return false;

	system_call ( call_close, file );

	return true;
}

bool host::remove_file ( const char* path ) {
	return system_call ( call_unlink_at, open_at_here, reinterpret_cast < long > ( path ), 0 ) == 0;
}

bool host::make_folder ( const char* path ) {
	long made = system_call ( call_mkdir_at, open_at_here, reinterpret_cast < long > ( path ), 0755 );

	return made == 0 || made == -17;
}

void host::print ( const char* text ) {
	system_call ( call_write, 1, reinterpret_cast < long > ( text ), base::length ( text ) );
}

int64_t host::read_input ( void* out, int64_t room ) {
	long got = system_call ( call_read, 0, reinterpret_cast < long > ( out ), static_cast < long > ( room ) );

	return got > 0 ? got : 0;
}

int64_t host::read_input_ready ( void* out, int64_t room ) {
	int32_t wait [ 2 ] = { 0, 1 };
	long none [ 2 ] = { 0, 0 };

	if ( system_call ( call_wait, reinterpret_cast < long > ( wait ), 1, reinterpret_cast < long > ( none ), 0, 8 ) <= 0 || !( wait [ 1 ] & 0x10000 ) )
		return 0;

	return read_input ( out, room );
}

#endif