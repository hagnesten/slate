#include "platform/files/files.h"
#include "platform/syscalls/syscalls.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

#if defined ( _WIN32 )

#include <windows.h>

bool platform::read_file ( const char* path, base::list < uint8_t >& out ) {
	wchar_t wide [ 1024 ];

	out.clear ( );
	base::widen ( path, wide, 1024 );

	HANDLE file = CreateFileW ( wide, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr );

	if ( file == INVALID_HANDLE_VALUE )
		return false;

	LARGE_INTEGER size = { };
	bool fine = GetFileSizeEx ( file, &size ) && size.QuadPart < 0x7FFFFFFF;

	if ( fine ) {
		out.resize ( static_cast < int32_t > ( size.QuadPart ) );

		int64_t at = 0;

		while ( fine && at < size.QuadPart ) {
			DWORD got = 0;

			fine = ReadFile ( file, out.data ( ) + at, static_cast < DWORD > ( base::least < int64_t > ( size.QuadPart - at, 1 << 24 ) ), &got, nullptr ) && got > 0;
			at += got;
		}
	}

	CloseHandle ( file );

	return fine;
}

bool platform::write_file ( const char* path, const void* data, int64_t size ) {
	wchar_t wide [ 1024 ];

	base::widen ( path, wide, 1024 );

	HANDLE file = CreateFileW ( wide, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr );

	if ( file == INVALID_HANDLE_VALUE )
		return false;

	bool fine = true;
	int64_t at = 0;

	while ( fine && at < size ) {
		DWORD put = 0;

		fine = WriteFile ( file, static_cast < const uint8_t* > ( data ) + at, static_cast < DWORD > ( base::least < int64_t > ( size - at, 1 << 24 ) ), &put, nullptr ) && put > 0;
		at += put;
	}

	CloseHandle ( file );

	return fine;
}

bool platform::file_exists ( const char* path ) {
	wchar_t wide [ 1024 ];

	base::widen ( path, wide, 1024 );

	return GetFileAttributesW ( wide ) != INVALID_FILE_ATTRIBUTES;
}

bool platform::remove_file ( const char* path ) {
	wchar_t wide [ 1024 ];

	base::widen ( path, wide, 1024 );

	return DeleteFileW ( wide ) != 0;
}

bool platform::make_folder ( const char* path ) {
	wchar_t wide [ 1024 ];

	base::widen ( path, wide, 1024 );

	return CreateDirectoryW ( wide, nullptr ) != 0 || GetLastError ( ) == ERROR_ALREADY_EXISTS;
}

void platform::print ( const char* text ) {
	HANDLE out = GetStdHandle ( STD_OUTPUT_HANDLE );
	DWORD put = 0;

	if ( out && out != INVALID_HANDLE_VALUE )
		WriteFile ( out, text, static_cast < DWORD > ( base::length ( text ) ), &put, nullptr );
}

#else

bool platform::read_file ( const char* path, base::list < uint8_t >& out ) {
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

bool platform::write_file ( const char* path, const void* data, int64_t size ) {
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

bool platform::file_exists ( const char* path ) {
	long file = system_call ( call_open_at, open_at_here, reinterpret_cast < long > ( path ), 0, 0 );

	if ( file < 0 )
		return false;

	system_call ( call_close, file );

	return true;
}

bool platform::remove_file ( const char* path ) {
	return system_call ( call_unlink_at, open_at_here, reinterpret_cast < long > ( path ), 0 ) == 0;
}

bool platform::make_folder ( const char* path ) {
	long made = system_call ( call_mkdir_at, open_at_here, reinterpret_cast < long > ( path ), 0755 );

	return made == 0 || made == -17;
}

void platform::print ( const char* text ) {
	system_call ( call_write, 1, reinterpret_cast < long > ( text ), base::length ( text ) );
}

#endif