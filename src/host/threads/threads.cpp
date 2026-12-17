#include "host/threads/threads.h"
#include "host/syscalls/syscalls.h"
#include "host/win32/win32.h"
#include "host/darwin/darwin.h"
#include "host/environment/environment.h"
#include "base/memory/memory.h"

host::share_pool host::share_now;

host::share_side_state host::share_side_now;

bool host::share_take_one ( share_job& job ) {
	if ( static_cast < int32_t > ( __atomic_load_n ( &job.next, __ATOMIC_ACQUIRE ) & 0x7FFFFFFF ) >= share_idle )
		return false;

	int64_t got = __atomic_fetch_add ( &job.next, 1, __ATOMIC_ACQ_REL );
	int32_t index = static_cast < int32_t > ( got & 0x7FFFFFFF );
	int32_t stamp = static_cast < int32_t > ( got >> 32 );
	share_work work = job.work;
	void* context = job.context;
	int32_t total = job.total;
	int32_t piece = job.piece;
	int32_t pieces = job.pieces;

	if ( __atomic_load_n ( &job.stamp, __ATOMIC_ACQUIRE ) != stamp || index >= pieces )
		return false;

	int32_t first = index * piece;
	int32_t last = first + piece < total ? first + piece : total;

	work ( context, first, last );
	__atomic_sub_fetch ( &job.left, 1, __ATOMIC_ACQ_REL );

	return true;
}

void host::share_take ( share_job& job ) {
	while ( share_take_one ( job ) ) { }
}

void host::share_pause ( int32_t round ) {
	if ( round < 64 ) {
#if defined ( __x86_64__ ) || defined ( _M_X64 )
		__asm__ volatile ( "pause" );
#else
		__asm__ volatile ( "yield" );
#endif
		return;
	}

#if defined ( _WIN32 )
	SwitchToThread ( );
#elif defined ( __APPLE__ )
	sched_yield ( );
#else
	system_call ( call_yield );
#endif
}

bool host::share_help ( ) {
	for ( share_job& job : share_now.jobs )
		if ( share_take_one ( job ) )
			return true;

	return false;
}

void host::share_loop ( ) {
	for ( ;; ) {
		share_wait ( );

		for ( share_job& each : share_now.jobs )
			share_take ( each );
	}
}

void host::share_side_loop ( ) {
	volatile char mark = 0;

	share_side_now.home = reinterpret_cast < uintptr_t > ( &mark );

	for ( ;; ) {
		share_side_sleep ( );
		share_side_now.work ( share_side_now.context, 0, 1 );
		__atomic_store_n ( &share_side_now.busy, 0, __ATOMIC_RELEASE );
	}
}

#if defined ( _WIN32 )

uint32_t host::share_main ( void* argument ) {
	share_loop ( );

	return 0;
}

int32_t host::share_cores ( ) {
	return static_cast < int32_t > ( GetActiveProcessorCount ( 0xFFFF ) );
}

bool host::share_spawn ( ) {
	if ( !share_now.signal )
		share_now.signal = CreateSemaphoreW ( nullptr, 0, 0x7FFFFFFF, nullptr );

	if ( !share_now.signal )
		return false;

	void* made = CreateThread ( nullptr, 4 * 1024 * 1024, share_main, nullptr, 0x10000, nullptr );

	if ( !made )
		return false;

	CloseHandle ( made );

	return true;
}

void host::share_wake ( int32_t count ) {
	ReleaseSemaphore ( share_now.signal, count, nullptr );
}

void host::share_wait ( ) {
	WaitForSingleObject ( share_now.signal, 0xFFFFFFFFu );
}

uint32_t host::share_side_main ( void* argument ) {
	share_side_loop ( );

	return 0;
}

bool host::share_side_spawn ( ) {
	share_side_now.signal = CreateSemaphoreW ( nullptr, 0, 0x7FFFFFFF, nullptr );

	if ( !share_side_now.signal )
		return false;

	void* made = CreateThread ( nullptr, 16 * 1024 * 1024, share_side_main, nullptr, 0x10000, nullptr );

	if ( !made )
		return false;

	CloseHandle ( made );

	return true;
}

void host::share_side_wake ( ) {
	ReleaseSemaphore ( share_side_now.signal, 1, nullptr );
}

void host::share_side_sleep ( ) {
	WaitForSingleObject ( share_side_now.signal, 0xFFFFFFFFu );
}

#elif defined ( __APPLE__ )

void* host::share_main ( void* argument ) {
	share_loop ( );

	return nullptr;
}

int32_t host::share_cores ( ) {
	int32_t cores = 1;
	size_t size = sizeof ( cores );

	if ( sysctlbyname ( "hw.activecpu", &cores, &size, nullptr, 0 ) != 0 )
		return 1;

	return cores;
}

bool host::share_spawn ( ) {
	if ( !share_now.signal ) {
		uint32_t made = 0;

		if ( semaphore_create ( mach_task_self_, &made, 0, 0 ) != 0 )
			return false;

		share_now.signal = reinterpret_cast < void* > ( static_cast < uintptr_t > ( made ) );
	}

	void* thread = nullptr;

	return pthread_create ( &thread, nullptr, share_main, nullptr ) == 0;
}

void host::share_wake ( int32_t count ) {
	for ( int32_t i = 0; i < count; i++ )
		semaphore_signal ( static_cast < uint32_t > ( reinterpret_cast < uintptr_t > ( share_now.signal ) ) );
}

void host::share_wait ( ) {
	semaphore_wait ( static_cast < uint32_t > ( reinterpret_cast < uintptr_t > ( share_now.signal ) ) );
}

void* host::share_side_main ( void* argument ) {
	share_side_loop ( );

	return nullptr;
}

bool host::share_side_spawn ( ) {
	uint32_t made = 0;
	void* thread = nullptr;

	if ( semaphore_create ( mach_task_self_, &made, 0, 0 ) != 0 )
		return false;

	share_side_now.signal = reinterpret_cast < void* > ( static_cast < uintptr_t > ( made ) );

	return pthread_create ( &thread, nullptr, share_side_main, nullptr ) == 0;
}

void host::share_side_wake ( ) {
	semaphore_signal ( static_cast < uint32_t > ( reinterpret_cast < uintptr_t > ( share_side_now.signal ) ) );
}

void host::share_side_sleep ( ) {
	semaphore_wait ( static_cast < uint32_t > ( reinterpret_cast < uintptr_t > ( share_side_now.signal ) ) );
}

#else

#if defined ( __x86_64__ )

__asm__ ( ".globl share_clone\nshare_clone:\n\tmov $56, %eax\n\txor %edx, %edx\n\txor %r10d, %r10d\n\txor %r8d, %r8d\n\tsyscall\n\ttest %rax, %rax\n\tjnz 1f\n\tpop %rax\n\tpop %rdi\n\tcall *%rax\n\tmov $60, %eax\n\txor %edi, %edi\n\tsyscall\n1:\n\tret\n" );

#else

__asm__ ( ".globl share_clone\nshare_clone:\n\tmov x8, #220\n\tmov x2, xzr\n\tmov x3, xzr\n\tmov x4, xzr\n\tsvc #0\n\tcbnz x0, 1f\n\tldp x9, x0, [sp]\n\tadd sp, sp, #16\n\tblr x9\n\tmov x8, #93\n\tmov x0, xzr\n\tsvc #0\n1:\n\tret\n" );

#endif

void host::share_main ( void* argument ) {
	share_loop ( );
}

int32_t host::share_cores ( ) {
	uint64_t mask [ 16 ] = { };
	long bytes = system_call ( call_affinity, 0, static_cast < long > ( sizeof ( mask ) ), reinterpret_cast < long > ( mask ) );
	int32_t cores = 0;

	if ( bytes <= 0 )
		return 1;

	for ( long i = 0; i < bytes / 8; i++ )
		cores += __builtin_popcountll ( mask [ i ] );

	return cores > 0 ? cores : 1;
}

bool host::share_spawn ( ) {
	long size = 4 * 1024 * 1024;
	long stack = system_call ( call_map, 0, size, 3, 0x22 | 0x4000 | 0x20000, -1, 0 );

	if ( stack < 0 && stack > -4096 )
		return false;

	uintptr_t* top = reinterpret_cast < uintptr_t* > ( stack + size );

	top [ -2 ] = reinterpret_cast < uintptr_t > ( share_main );
	top [ -1 ] = 0;

	return share_clone ( 0x100 | 0x200 | 0x400 | 0x800 | 0x10000 | 0x40000, top - 2 ) > 0;
}

void host::share_wake ( int32_t count ) {
	__atomic_add_fetch ( &share_now.tokens, count, __ATOMIC_ACQ_REL );
	system_call ( call_futex, reinterpret_cast < long > ( &share_now.tokens ), 129, count );
}

void host::share_wait ( ) {
	for ( int32_t round = 0;; round++ ) {
		int32_t seen = __atomic_load_n ( &share_now.tokens, __ATOMIC_ACQUIRE );

		if ( seen > 0 ) {
			if ( __atomic_compare_exchange_n ( &share_now.tokens, &seen, seen - 1, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE ) )
				return;

			continue;
		}

		if ( round < 4000 ) {
#if defined ( __x86_64__ )
			__asm__ volatile ( "pause" );
#else
			__asm__ volatile ( "yield" );
#endif
			continue;
		}

		system_call ( call_futex, reinterpret_cast < long > ( &share_now.tokens ), 128, 0, 0 );
	}
}

void host::share_side_main ( void* argument ) {
	share_side_loop ( );
}

bool host::share_side_spawn ( ) {
	long size = 16 * 1024 * 1024;
	long stack = system_call ( call_map, 0, size, 3, 0x22 | 0x4000 | 0x20000, -1, 0 );

	if ( stack < 0 && stack > -4096 )
		return false;

	uintptr_t* top = reinterpret_cast < uintptr_t* > ( stack + size );

	top [ -2 ] = reinterpret_cast < uintptr_t > ( share_side_main );
	top [ -1 ] = 0;

	return share_clone ( 0x100 | 0x200 | 0x400 | 0x800 | 0x10000 | 0x40000, top - 2 ) > 0;
}

void host::share_side_wake ( ) {
	__atomic_add_fetch ( &share_side_now.tokens, 1, __ATOMIC_ACQ_REL );
	system_call ( call_futex, reinterpret_cast < long > ( &share_side_now.tokens ), 129, 1 );
}

void host::share_side_sleep ( ) {
	for ( int32_t round = 0;; round++ ) {
		int32_t seen = __atomic_load_n ( &share_side_now.tokens, __ATOMIC_ACQUIRE );

		if ( seen > 0 ) {
			if ( __atomic_compare_exchange_n ( &share_side_now.tokens, &seen, seen - 1, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE ) )
				return;

			continue;
		}

		if ( round < 4000 ) {
#if defined ( __x86_64__ )
			__asm__ volatile ( "pause" );
#else
			__asm__ volatile ( "yield" );
#endif
			continue;
		}

		system_call ( call_futex, reinterpret_cast < long > ( &share_side_now.tokens ), 128, 0, 0 );
	}
}

#endif

void host::share_start ( ) {
	if ( share_now.started )
		return;

	volatile char mark = 0;

	share_now.started = true;
	share_now.home = reinterpret_cast < uintptr_t > ( &mark );

	char given [ 16 ] = { };
	int32_t wanted = share_cores ( ) - 1;

	if ( environment_read ( "SLATE_THREADS", given, sizeof ( given ) ) ) {
		wanted = 0;

		for ( int32_t i = 0; given [ i ] >= '0' && given [ i ] <= '9'; i++ )
			wanted = wanted * 10 + ( given [ i ] - '0' );

		wanted--;
	}

	wanted = wanted < 0 ? 0 : wanted > share_most ? share_most : wanted;

	for ( int32_t i = 0; i < wanted; i++ ) {
		if ( !share_spawn ( ) )
			break;

		share_now.workers++;
	}
}

int32_t host::share_hands ( ) {
	share_start ( );

	int32_t hands = share_now.workers + 1;

	return share_now.limit > 0 && share_now.limit < hands ? share_now.limit : hands;
}

void host::share_rows ( share_work work, void* context, int32_t total, int32_t smallest ) {
	if ( total <= 0 )
		return;

	int32_t hands = share_hands ( );

	if ( hands < 2 || total < smallest * 2 ) {
		work ( context, 0, total );

		return;
	}

	int32_t pieces = total < hands * 4 ? total : hands * 4;
	int32_t piece = ( total + pieces - 1 ) / pieces;

	share_run ( work, context, total, piece < smallest ? smallest : piece );
}

void host::share_each ( share_work work, void* context, int32_t total ) {
	if ( total <= 0 )
		return;

	if ( share_hands ( ) < 2 || total < 2 ) {
		work ( context, 0, total );

		return;
	}

	share_run ( work, context, total, 1 );
}

int32_t host::share_claim ( ) {
	volatile char mark = 0;
	uintptr_t here = reinterpret_cast < uintptr_t > ( &mark );
	bool first = here + share_reach_down >= share_now.home && here <= share_now.home + share_reach_up;
	bool second = share_side_now.home != 0 && here + share_reach_down >= share_side_now.home && here <= share_side_now.home + share_reach_up;

	if ( !first && !second )
		return -1;

	for ( int32_t i = 0; i < share_jobs; i++ ) {
		int32_t idle = 0;

		if ( __atomic_compare_exchange_n ( &share_now.jobs [ i ].busy, &idle, 1, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE ) )
			return i;
	}

	return -1;
}

void host::share_post ( share_job& job, share_work work, void* context, int32_t total, int32_t piece, int32_t wake ) {
	int32_t stamp = ( __atomic_load_n ( &job.stamp, __ATOMIC_ACQUIRE ) + 1 ) & 0x3FFFFFFF;

	__atomic_store_n ( &job.stamp, stamp, __ATOMIC_SEQ_CST );
	job.work = work;
	job.context = context;
	job.total = total;
	job.piece = piece;
	job.pieces = ( total + piece - 1 ) / piece;
	__atomic_store_n ( &job.left, job.pieces, __ATOMIC_RELEASE );
	__atomic_store_n ( &job.next, static_cast < int64_t > ( stamp ) << 32, __ATOMIC_SEQ_CST );

	if ( wake > 0 )
		share_wake ( wake );
}

void host::share_finish ( share_job& job ) {
	for ( int32_t round = 0; __atomic_load_n ( &job.left, __ATOMIC_ACQUIRE ) > 0; round++ )
		share_pause ( round );

	__atomic_store_n ( &job.next, ( static_cast < int64_t > ( __atomic_load_n ( &job.stamp, __ATOMIC_ACQUIRE ) ) << 32 ) | share_idle, __ATOMIC_SEQ_CST );
	__atomic_store_n ( &job.busy, 0, __ATOMIC_RELEASE );
}

void host::share_run ( share_work work, void* context, int32_t total, int32_t piece ) {
	int32_t hands = share_hands ( );
	int32_t slot = share_claim ( );

	if ( slot < 0 ) {
		work ( context, 0, total );

		return;
	}

	share_job& job = share_now.jobs [ slot ];
	int32_t pieces = ( total + piece - 1 ) / piece;

	share_post ( job, work, context, total, piece, pieces - 1 < hands - 1 ? pieces - 1 : hands - 1 );
	share_take ( job );
	share_finish ( job );
}

void host::share_copy ( void* to, const void* from, size_t bytes ) {
	share_copy_job job;

	job.to = static_cast < uint8_t* > ( to );
	job.from = static_cast < const uint8_t* > ( from );
	job.bytes = bytes;
	share_rows ( share_copy_parts, &job, static_cast < int32_t > ( ( bytes + 65535 ) / 65536 ), 4 );
}

void host::share_copy_parts ( void* context, int32_t first, int32_t last ) {
	share_copy_job& job = *static_cast < share_copy_job* > ( context );
	size_t start = static_cast < size_t > ( first ) * 65536;
	size_t end = static_cast < size_t > ( last ) * 65536;

	end = end < job.bytes ? end : job.bytes;

	if ( end > start )
		base::copy ( job.to + start, job.from + start, end - start );
}

int32_t host::share_launch ( share_work work, void* context, int32_t total, int32_t piece ) {
	int32_t hands = share_hands ( );

	if ( hands < 2 || total <= 0 )
		return -1;

	int32_t slot = share_claim ( );

	if ( slot < 0 )
		return -1;

	int32_t pieces = ( total + piece - 1 ) / piece;

	share_post ( share_now.jobs [ slot ], work, context, total, piece, pieces < hands - 1 ? pieces : hands - 1 );

	return slot;
}

void host::share_join ( int32_t slot ) {
	if ( slot < 0 || slot >= share_jobs )
		return;

	share_take ( share_now.jobs [ slot ] );
	share_finish ( share_now.jobs [ slot ] );
}

bool host::share_side ( share_work work, void* context ) {
	if ( share_hands ( ) < 2 )
		return false;

	if ( !share_side_now.tried ) {
		share_side_now.tried = true;
		share_side_now.ready = share_side_spawn ( );
	}

	if ( !share_side_now.ready )
		return false;

	share_side_wait ( );
	share_side_now.work = work;
	share_side_now.context = context;
	__atomic_store_n ( &share_side_now.busy, 1, __ATOMIC_RELEASE );
	share_side_wake ( );

	return true;
}

void host::share_side_wait ( ) {
	for ( int32_t round = 0; __atomic_load_n ( &share_side_now.busy, __ATOMIC_ACQUIRE ) != 0; round++ )
		share_pause ( round );
}