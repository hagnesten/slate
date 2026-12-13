#pragma once

#include "base/types/types.h"

#if defined ( __APPLE__ )

namespace darwin {
	struct pollfd {
		int32_t fd;
		int16_t events;
		int16_t revents;
	};

	struct timespec {
		int64_t seconds;
		int64_t nanos;
	};

	struct unix_address {
		uint8_t length;
		uint8_t family;
		char path [ 104 ];
	};

	struct linux_unix_address {
		uint16_t family;
		char path [ 108 ];
	};

	struct dirent {
		uint64_t inode;
		uint64_t seek;
		uint16_t length;
		uint16_t name_length;
		uint8_t type;
		char name [ 1024 ];
	};

	constexpr int32_t at_here = -2;

	constexpr int32_t remove_folder = 0x80;

	constexpr int32_t clock_monotonic = 6;
}

extern "C" {
	long read ( int32_t file, void* data, size_t size );
	long write ( int32_t file, const void* data, size_t size );
	int32_t close ( int32_t file );
	int64_t lseek ( int32_t file, int64_t offset, int32_t whence );
	long pread ( int32_t file, void* data, size_t size, int64_t offset );
	long pwrite ( int32_t file, const void* data, size_t size, int64_t offset );
	void* mmap ( void* at, size_t size, int32_t protect, int32_t flags, int32_t file, int64_t offset );
	int32_t munmap ( void* at, size_t size );
	int32_t openat ( int32_t folder, const char* path, int32_t flags, ... );
	int32_t mkdirat ( int32_t folder, const char* path, uint16_t mode );
	int32_t unlinkat ( int32_t folder, const char* path, int32_t flags );
	int32_t poll ( darwin::pollfd* fds, uint32_t count, int32_t milliseconds );
	int32_t socket ( int32_t domain, int32_t type, int32_t protocol );
	int32_t connect ( int32_t link, const void* address, uint32_t length );
	int32_t socketpair ( int32_t domain, int32_t type, int32_t protocol, int32_t* ends );
	int32_t nanosleep ( const darwin::timespec* wait, darwin::timespec* left );
	int32_t clock_gettime ( int32_t clock, darwin::timespec* out );
	long __getdirentries64 ( int32_t file, void* data, size_t size, int64_t* base );
	int32_t* __error ( );
#if defined ( __x86_64__ )
	int32_t fstatat ( int32_t folder, const char* path, void* out, int32_t flags ) __asm__ ( "_fstatat$INODE64" );
#else
	int32_t fstatat ( int32_t folder, const char* path, void* out, int32_t flags );
#endif
	void _exit ( int32_t code );
	int32_t pthread_create ( void** thread, const void* attributes, void* ( *start ) ( void* ), void* argument );
	int32_t sysctlbyname ( const char* name, void* out, size_t* size, void* value, size_t value_size );
	int32_t semaphore_create ( uint32_t task, uint32_t* semaphore, int32_t policy, int32_t value );
	int32_t semaphore_signal ( uint32_t semaphore );
	int32_t semaphore_wait ( uint32_t semaphore );
	int32_t sched_yield ( );
	extern uint32_t mach_task_self_;
}

#endif