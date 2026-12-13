#include "host/darwin/darwin.h"
#include "host/syscalls/syscalls.h"

#if defined ( __APPLE__ )

long host::darwin_open_flags ( long linux_flags ) {
	long out = linux_flags & 3;

	out |= linux_flags & 0100 ? 0x200 : 0;
	out |= linux_flags & 0200 ? 0x800 : 0;
	out |= linux_flags & 01000 ? 0x400 : 0;
	out |= linux_flags & 02000 ? 0x8 : 0;
	out |= linux_flags & 04000 ? 0x4 : 0;
	out |= linux_flags & 0200000 ? 0x100000 : 0;
	out |= linux_flags & 02000000 ? 0x1000000 : 0;

	return out;
}

long host::darwin_read_folder ( long file, uint8_t* out, long room ) {
	uint8_t chunk [ 8192 ];
	int64_t base = 0;
	long got = __getdirentries64 ( static_cast < int32_t > ( file ), chunk, sizeof ( chunk ), &base );
	long at = 0;
	long used = 0;

	if ( got < 0 )
		return -*__error ( );

	while ( at < got ) {
		const darwin::dirent* entry = reinterpret_cast < const darwin::dirent* > ( chunk + at );
		long length = ( 19 + entry->name_length + 1 + 7 ) & ~7l;

		if ( entry->length == 0 || used + length > room )
			break;

		uint8_t* put = out + used;

		*reinterpret_cast < uint64_t* > ( put ) = entry->inode;
		*reinterpret_cast < int64_t* > ( put + 8 ) = static_cast < int64_t > ( entry->seek );
		*reinterpret_cast < uint16_t* > ( put + 16 ) = static_cast < uint16_t > ( length );
		put [ 18 ] = entry->type;

		for ( int32_t i = 0; i < entry->name_length; i++ )
			put [ 19 + i ] = static_cast < uint8_t > ( entry->name [ i ] );

		for ( long i = 19 + entry->name_length; i < length; i++ )
			put [ i ] = 0;

		used += length;
		at += entry->length;
	}

	return used;
}

long host::system_call ( long number, long a, long b, long c, long d, long e, long f ) {
	long result = -1;
	int32_t here = static_cast < int32_t > ( a == open_at_here ? darwin::at_here : a );

	if ( number == call_read )
		result = read ( static_cast < int32_t > ( a ), reinterpret_cast < void* > ( b ), static_cast < size_t > ( c ) );
	else if ( number == call_write )
		result = write ( static_cast < int32_t > ( a ), reinterpret_cast < const void* > ( b ), static_cast < size_t > ( c ) );
	else if ( number == call_close )
		result = close ( static_cast < int32_t > ( a ) );
	else if ( number == call_seek )
		result = lseek ( static_cast < int32_t > ( a ), b, static_cast < int32_t > ( c ) );
	else if ( number == call_read_at )
		result = pread ( static_cast < int32_t > ( a ), reinterpret_cast < void* > ( b ), static_cast < size_t > ( c ), d );
	else if ( number == call_write_at )
		result = pwrite ( static_cast < int32_t > ( a ), reinterpret_cast < const void* > ( b ), static_cast < size_t > ( c ), d );
	else if ( number == call_map ) {
		int32_t flags = static_cast < int32_t > ( ( d & 3 ) | ( d & 0x20 ? 0x1000 : 0 ) );
		void* made = mmap ( reinterpret_cast < void* > ( a ), static_cast < size_t > ( b ), static_cast < int32_t > ( c ), flags, static_cast < int32_t > ( e ), f );

		if ( made == reinterpret_cast < void* > ( -1l ) )
			return -*__error ( );

		return reinterpret_cast < long > ( made );
	}
	else if ( number == call_unmap )
		result = munmap ( reinterpret_cast < void* > ( a ), static_cast < size_t > ( b ) );
	else if ( number == call_open_at )
		result = openat ( here, reinterpret_cast < const char* > ( b ), static_cast < int32_t > ( darwin_open_flags ( c ) ), static_cast < int32_t > ( d ) );
	else if ( number == call_mkdir_at )
		result = mkdirat ( here, reinterpret_cast < const char* > ( b ), static_cast < uint16_t > ( c ) );
	else if ( number == call_unlink_at )
		result = unlinkat ( here, reinterpret_cast < const char* > ( b ), c & 0x200 ? darwin::remove_folder : 0 );
	else if ( number == call_read_folder )
		return darwin_read_folder ( a, reinterpret_cast < uint8_t* > ( b ), c );
	else if ( number == call_wait ) {
		const darwin::timespec* limit = reinterpret_cast < const darwin::timespec* > ( c );
		int32_t milliseconds = limit ? static_cast < int32_t > ( limit->seconds * 1000 + limit->nanos / 1000000 ) : -1;

		result = poll ( reinterpret_cast < darwin::pollfd* > ( a ), static_cast < uint32_t > ( b ), milliseconds );
	}
	else if ( number == call_socket )
		result = socket ( static_cast < int32_t > ( a ), static_cast < int32_t > ( b ), static_cast < int32_t > ( c ) );
	else if ( number == call_connect ) {
		const darwin::linux_unix_address* given = reinterpret_cast < const darwin::linux_unix_address* > ( b );
		darwin::unix_address address = { };
		int32_t length = 0;

		while ( length < 103 && given->path [ length ] ) {
			address.path [ length ] = given->path [ length ];
			length++;
		}

		address.family = static_cast < uint8_t > ( given->family );
		address.length = static_cast < uint8_t > ( 2 + length + 1 );
		result = connect ( static_cast < int32_t > ( a ), &address, address.length );
	}
	else if ( number == call_pair )
		result = socketpair ( static_cast < int32_t > ( a ), static_cast < int32_t > ( b ), static_cast < int32_t > ( c ), reinterpret_cast < int32_t* > ( d ) );
	else if ( number == call_sleep )
		result = nanosleep ( reinterpret_cast < const darwin::timespec* > ( a ), reinterpret_cast < darwin::timespec* > ( b ) );
	else if ( number == call_clock ) {
		darwin::timespec* out = reinterpret_cast < darwin::timespec* > ( b );

		result = clock_gettime ( a == 1 ? darwin::clock_monotonic : static_cast < int32_t > ( a ), out );
	}
	else if ( number == call_stat ) {
		uint8_t stat [ 144 ] = { };
		uint8_t* out = reinterpret_cast < uint8_t* > ( c );

		result = fstatat ( here, reinterpret_cast < const char* > ( b ), stat, 0 );

		if ( result >= 0 ) {
			for ( int32_t i = 0; i < 16; i++ )
				out [ 88 + i ] = stat [ 48 + i ];
		}
	}
	else if ( number == call_exit )
		_exit ( static_cast < int32_t > ( a ) );

	if ( result < 0 )
		return -*__error ( );

	return result;
}

#endif