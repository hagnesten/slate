#pragma once

#include "base/types/types.h"

namespace plugins {
	using guard_body = void ( * ) ( void* user );

	constexpr int32_t guard_slot_count = 128;

	constexpr int32_t guard_context_bytes = 1280;

	struct guard_slot {
		volatile uint64_t thread = 0;
		volatile int32_t armed = 0;
		volatile int32_t crashed = 0;
		volatile uint32_t signal = 0;
		alignas ( 16 ) uint8_t context [ guard_context_bytes ] = { };
	};

	struct guard_state {
		bool installed = false;
		guard_slot slots [ guard_slot_count ];
		volatile int32_t crashes = 0;
	};

	struct guard_pointers {
		uint32_t* record = nullptr;
		void* context = nullptr;
	};

#if defined ( __APPLE__ )
	struct guard_action {
		void ( *handler ) ( int32_t number, void* information, void* context ) = nullptr;
		uint32_t mask = 0;
		int32_t flags = 0;
	};
#else
	struct guard_action {
		void ( *handler ) ( int32_t number, void* information, void* context ) = nullptr;
		uint64_t mask [ 16 ] = { };
		int32_t flags = 0;
		void* restorer = nullptr;
	};
#endif

	extern guard_state guard_now;

	uint64_t guard_thread ( );

	guard_slot* guard_slot_for ( uint64_t thread );

	guard_slot* guard_installed_slot ( );

	bool guard_install ( );

	bool guard_run ( guard_body body, void* user, uint32_t& signal );

	long guard_windows ( void* pointers );

	void guard_posix ( int32_t number, void* information, void* context );
}

#if !defined ( _WIN32 )
extern "C" {
	int sigaction ( int number, const plugins::guard_action* action, plugins::guard_action* old );
#if defined ( __APPLE__ )
	int sigsetjmp ( void* place, int keep_mask ) __attribute__ ( ( returns_twice ) );
	void* pthread_self ( );
#else
	int __sigsetjmp ( void* place, int keep_mask ) __attribute__ ( ( returns_twice ) );
#endif
	[[noreturn]] void siglongjmp ( void* place, int value );
}
#endif