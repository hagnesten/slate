#include "plugins/plugin_guard/plugin_guard.h"
#include "host/win32/win32.h"
#include "host/syscalls/syscalls.h"
#include "base/memory/memory.h"

plugins::guard_state plugins::guard_now;

uint64_t plugins::guard_thread ( ) {
#if defined ( _WIN32 )
	return static_cast < uint64_t > ( GetCurrentThreadId ( ) ) + 1;
#elif defined ( __APPLE__ )
	return reinterpret_cast < uint64_t > ( pthread_self ( ) );
#elif defined ( __aarch64__ )
	return static_cast < uint64_t > ( host::system_call ( 178 ) );
#else
	return static_cast < uint64_t > ( host::system_call ( 186 ) );
#endif
}

plugins::guard_slot* plugins::guard_slot_for ( uint64_t thread ) {
	for ( int32_t i = 0; i < guard_slot_count; i++ )
		if ( guard_now.slots [ i ].thread == thread )
			return &guard_now.slots [ i ];

	for ( int32_t i = 0; i < guard_slot_count; i++ )
		if ( guard_now.slots [ i ].thread == 0 && __sync_bool_compare_and_swap ( &guard_now.slots [ i ].thread, 0ull, thread ) )
			return &guard_now.slots [ i ];

	return nullptr;
}

bool plugins::guard_install ( ) {
	if ( guard_now.installed )
		return true;

#if defined ( _WIN32 )
	if ( !AddVectoredExceptionHandler ( 1, guard_windows ) )
		return false;
#else
	guard_action made;
	const int32_t numbers [ 4 ] = { 4, 7, 8, 11 };

	made.handler = guard_posix;
	made.flags = 4;

	for ( int32_t number : numbers )
		if ( sigaction ( number, &made, nullptr ) != 0 )
			return false;
#endif

	guard_now.installed = true;

	return true;
}

#if defined ( _WIN32 )
bool plugins::guard_run ( guard_body body, void* user, uint32_t& signal ) {
	guard_slot* slot = guard_installed_slot ( );

	if ( !slot || slot->armed ) {
		body ( user );

		return true;
	}

	slot->crashed = 0;
	slot->armed = 1;
	RtlCaptureContext ( slot->context );

	if ( slot->crashed ) {
		slot->armed = 0;
		signal = slot->signal;

		return false;
	}

	body ( user );
	slot->armed = 0;

	return true;
}
#else
bool plugins::guard_run ( guard_body body, void* user, uint32_t& signal ) {
	guard_slot* slot = guard_installed_slot ( );

	if ( !slot || slot->armed ) {
		body ( user );

		return true;
	}

	slot->crashed = 0;
	slot->armed = 1;

#if defined ( __APPLE__ )
	if ( sigsetjmp ( slot->context, 1 ) != 0 ) {
#else
	if ( __sigsetjmp ( slot->context, 1 ) != 0 ) {
#endif
		slot->armed = 0;
		signal = slot->signal;

		return false;
	}

	body ( user );
	slot->armed = 0;

	return true;
}
#endif

plugins::guard_slot* plugins::guard_installed_slot ( ) {
	if ( !guard_install ( ) )
		return nullptr;

	return guard_slot_for ( guard_thread ( ) );
}

long plugins::guard_windows ( void* pointers ) {
#if defined ( _WIN32 )
	guard_pointers* given = static_cast < guard_pointers* > ( pointers );
	uint32_t code = given->record ? given->record [ 0 ] : 0;
	const uint32_t faults [ 9 ] = { 0xC0000005u, 0xC000001Du, 0xC0000094u, 0xC0000095u, 0xC0000096u, 0xC00000FDu, 0xC000008Cu, 0x80000002u, 0xC0000090u };
	bool fault = false;

	for ( uint32_t each : faults )
		fault = fault || code == each;

	if ( !fault )
		return 0;

	guard_slot* slot = guard_slot_for ( guard_thread ( ) );

	if ( !slot || !slot->armed )
		return 0;

	slot->armed = 0;
	slot->crashed = 1;
	slot->signal = code;
	__sync_fetch_and_add ( &guard_now.crashes, 1 );
	base::copy ( given->context, slot->context, 1232 );

	return -1;
#else
	( void ) pointers;

	return 0;
#endif
}

void plugins::guard_posix ( int32_t number, void* information, void* context ) {
#if !defined ( _WIN32 )
	( void ) information;
	( void ) context;

	guard_slot* slot = guard_slot_for ( guard_thread ( ) );

	if ( !slot || !slot->armed ) {
		guard_action plain;

		sigaction ( number, &plain, nullptr );

		return;
	}

	slot->armed = 0;
	slot->crashed = 1;
	slot->signal = static_cast < uint32_t > ( number );
	__sync_fetch_and_add ( &guard_now.crashes, 1 );
	siglongjmp ( slot->context, 1 );
#else
	( void ) number;
	( void ) information;
	( void ) context;
#endif
}