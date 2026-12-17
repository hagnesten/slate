#include "host/files/files.h"
#include "host/syscalls/syscalls.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"
#include "host/win32/win32.h"

bool host::print_to_errors = false;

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

bool host::read_part ( const char* path, int64_t offset, int32_t size, base::list < uint8_t >& out ) {
	wchar_t wide [ 1024 ];
	uint32_t got = 0;

	out.clear ( );
	base::widen ( path, wide, 1024 );

	win32::handle file = CreateFileW ( wide, win32::generic_read, win32::share_read, nullptr, win32::open_existing, win32::attribute_normal, nullptr );

	if ( file == win32::bad_handle ( ) )
		return false;

	out.resize ( size );

	bool fine = size >= 0 && SetFilePointerEx ( file, offset, nullptr, 0 ) && ReadFile ( file, out.data ( ), static_cast < uint32_t > ( size ), &got, nullptr );

	CloseHandle ( file );
	out.resize ( fine ? static_cast < int32_t > ( got ) : 0 );

	return fine && static_cast < int32_t > ( got ) == size;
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

bool host::stream_open ( file_stream& into, const char* path ) {
	wchar_t wide [ 1024 ];

	into = file_stream { };
	base::widen ( path, wide, 1024 );

	win32::handle file = CreateFileW ( wide, win32::generic_write, 0, nullptr, win32::create_always, win32::attribute_normal, nullptr );

	if ( file == win32::bad_handle ( ) ) {
		into.failed = true;

		return false;
	}

	into.handle = reinterpret_cast < intptr_t > ( file );

	return true;
}

bool host::stream_write ( file_stream& into, const void* data, int64_t size ) {
	int64_t at = 0;

	if ( into.handle == -1 || into.failed )
		return false;

	while ( at < size ) {
		uint32_t put = 0;

		if ( !WriteFile ( reinterpret_cast < win32::handle > ( into.handle ), static_cast < const uint8_t* > ( data ) + at, static_cast < uint32_t > ( base::least < int64_t > ( size - at, 1 << 24 ) ), &put, nullptr ) || put == 0 ) {
			into.failed = true;

			return false;
		}

		at += put;
	}

	into.written += size;

	return true;
}

bool host::stream_patch ( file_stream& into, int64_t at, const void* data, int32_t size ) {
	win32::handle file = reinterpret_cast < win32::handle > ( into.handle );
	uint32_t put = 0;

	if ( into.handle == -1 || into.failed || at < 0 || at + size > into.written )
		return false;

	bool fine = SetFilePointerEx ( file, at, nullptr, 0 ) && WriteFile ( file, data, static_cast < uint32_t > ( size ), &put, nullptr ) && put == static_cast < uint32_t > ( size ) && SetFilePointerEx ( file, 0, nullptr, 2 );

	into.failed = into.failed || !fine;

	return fine;
}

bool host::stream_close ( file_stream& into ) {
	bool fine = into.handle != -1 && !into.failed;

	if ( into.handle != -1 )
		CloseHandle ( reinterpret_cast < win32::handle > ( into.handle ) );

	into.handle = -1;

	return fine;
}

bool host::file_exists ( const char* path ) {
	wchar_t wide [ 1024 ];

	base::widen ( path, wide, 1024 );

	return GetFileAttributesW ( wide ) != win32::no_attributes;
}

int64_t host::file_stamp ( const char* path ) {
	wchar_t wide [ 1024 ];
	uint32_t data [ 9 ] = { };

	base::widen ( path, wide, 1024 );

	if ( !GetFileAttributesExW ( wide, 0, data ) )
		return -1;

	return static_cast < int64_t > ( static_cast < uint64_t > ( data [ 6 ] ) << 32 | data [ 5 ] );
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

bool host::list_folder ( const char* path, base::list < folder_entry >& out ) {
	wchar_t wide [ 1024 ];
	char name [ 1024 ];
	base::writer pattern;
	win32::find_data found;

	out.clear ( );
	pattern.add ( path ).add ( base::ends ( path, "\\" ) || base::ends ( path, "/" ) ? "*" : "\\*" );
	base::widen ( pattern.get ( ), wide, 1024 );

	win32::handle search = FindFirstFileW ( wide, &found );

	if ( search == win32::bad_handle ( ) )
		return false;

	do {
		base::narrow ( found.name, name, 1024 );

		if ( base::equal ( name, "." ) || base::equal ( name, ".." ) )
			continue;

		folder_entry& made = out.emplace ( );

		made.name = base::text ( name );
		made.folder = ( found.attributes & win32::attribute_folder ) != 0;
	} while ( FindNextFileW ( search, &found ) );

	FindClose ( search );

	return true;
}

void host::print ( const char* text ) {
	win32::handle out = GetStdHandle ( print_to_errors ? win32::standard_error : win32::standard_output );
	uint32_t put = 0;

	if ( out && out != win32::bad_handle ( ) )
		WriteFile ( out, text, static_cast < uint32_t > ( base::length ( text ) ), &put, nullptr );
}

void host::print_reply ( const char* text, int64_t bytes ) {
	win32::handle out = GetStdHandle ( win32::standard_output );
	uint32_t put = 0;

	if ( out && out != win32::bad_handle ( ) )
		WriteFile ( out, text, static_cast < uint32_t > ( bytes ), &put, nullptr );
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

bool host::read_part ( const char* path, int64_t offset, int32_t size, base::list < uint8_t >& out ) {
	out.clear ( );

	long file = system_call ( call_open_at, open_at_here, reinterpret_cast < long > ( path ), 0, 0 );

	if ( file < 0 || size < 0 )
		return false;

	out.resize ( size );

	long got = system_call ( call_read_at, file, reinterpret_cast < long > ( out.data ( ) ), size, static_cast < long > ( offset ) );

	system_call ( call_close, file );
	out.resize ( got > 0 ? static_cast < int32_t > ( got ) : 0 );

	return got == size;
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

bool host::stream_open ( file_stream& into, const char* path ) {
	into = file_stream { };

	long file = system_call ( call_open_at, open_at_here, reinterpret_cast < long > ( path ), 01101, 0644 );

	if ( file < 0 ) {
		into.failed = true;

		return false;
	}

	into.handle = file;

	return true;
}

bool host::stream_write ( file_stream& into, const void* data, int64_t size ) {
	int64_t at = 0;

	if ( into.handle == -1 || into.failed )
		return false;

	while ( at < size ) {
		long put = system_call ( call_write, static_cast < long > ( into.handle ), reinterpret_cast < long > ( static_cast < const uint8_t* > ( data ) + at ), static_cast < long > ( base::least < int64_t > ( size - at, 1 << 24 ) ) );

		if ( put <= 0 ) {
			into.failed = true;

			return false;
		}

		at += put;
	}

	into.written += size;

	return true;
}

bool host::stream_patch ( file_stream& into, int64_t at, const void* data, int32_t size ) {
	if ( into.handle == -1 || into.failed || at < 0 || at + size > into.written )
		return false;

	bool fine = system_call ( call_write_at, static_cast < long > ( into.handle ), reinterpret_cast < long > ( data ), size, static_cast < long > ( at ) ) == size;

	into.failed = into.failed || !fine;

	return fine;
}

bool host::stream_close ( file_stream& into ) {
	bool fine = into.handle != -1 && !into.failed;

	if ( into.handle != -1 )
		system_call ( call_close, static_cast < long > ( into.handle ) );

	into.handle = -1;

	return fine;
}

int64_t host::file_stamp ( const char* path ) {
	uint8_t data [ 256 ] = { };
	int64_t seconds = 0;
	int64_t nanos = 0;

	if ( system_call ( call_stat, open_at_here, reinterpret_cast < long > ( path ), reinterpret_cast < long > ( data ), 0 ) < 0 )
		return -1;

	base::copy ( &seconds, data + 88, 8 );
	base::copy ( &nanos, data + 96, 8 );

	return seconds * 1000000000 + nanos;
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

bool host::list_folder ( const char* path, base::list < folder_entry >& out ) {
	uint8_t chunk [ 8192 ];

	out.clear ( );

	long folder = system_call ( call_open_at, open_at_here, reinterpret_cast < long > ( path ), open_folder, 0 );

	if ( folder < 0 )
		return false;

	for ( ;; ) {
		long got = system_call ( call_read_folder, folder, reinterpret_cast < long > ( chunk ), static_cast < long > ( sizeof ( chunk ) ) );

		if ( got <= 0 )
			break;

		for ( long at = 0; at + 19 < got; ) {
			uint16_t span = static_cast < uint16_t > ( chunk [ at + 16 ] | ( chunk [ at + 17 ] << 8 ) );
			uint8_t kind = chunk [ at + 18 ];
			const char* name = reinterpret_cast < const char* > ( chunk + at + 19 );

			if ( span == 0 )
				break;

			if ( !base::equal ( name, "." ) && !base::equal ( name, ".." ) ) {
				folder_entry& made = out.emplace ( );

				made.name = base::text ( name );
				made.folder = kind == 4;

				if ( kind == 0 || kind == 10 ) {
					base::writer full;

					full.add ( path ).add ( base::ends ( path, "/" ) ? "" : "/" ).add ( name );

					long inner = system_call ( call_open_at, open_at_here, reinterpret_cast < long > ( full.get ( ) ), open_folder, 0 );

					made.folder = inner >= 0;

					if ( inner >= 0 )
						system_call ( call_close, inner );
				}
			}

			at += span;
		}
	}

	system_call ( call_close, folder );

	return true;
}

void host::print ( const char* text ) {
	system_call ( call_write, print_to_errors ? 2 : 1, reinterpret_cast < long > ( text ), base::length ( text ) );
}

void host::print_reply ( const char* text, int64_t bytes ) {
	system_call ( call_write, 1, reinterpret_cast < long > ( text ), static_cast < long > ( bytes ) );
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