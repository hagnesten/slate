#pragma once

#include "base/types/types.h"

namespace host {
	using share_work = void ( * ) ( void* context, int32_t first, int32_t last );

	constexpr int32_t share_most = 32;

	struct share_copy_job {
		uint8_t* to = nullptr;
		const uint8_t* from = nullptr;
		size_t bytes = 0;
	};

	constexpr int32_t share_jobs = 4;

	struct share_job {
		share_work work = nullptr;
		void* context = nullptr;
		int32_t total = 0;
		int32_t piece = 1;
		int32_t pieces = 0;
		volatile int64_t next = 1 << 30;
		volatile int32_t stamp = 0;
		volatile int32_t left = 0;
		volatile int32_t busy = 0;
		int32_t spare [ 8 ] = { };
	};

	constexpr int32_t share_idle = 1 << 30;

	struct share_pool {
		bool started = false;
		int32_t limit = 0;
		int32_t workers = 0;
		share_job jobs [ share_jobs ];
		volatile int32_t tokens = 0;
		void* signal = nullptr;
		uintptr_t home = 0;
	};

	constexpr uintptr_t share_reach_down = 6 * 1024 * 1024;

	constexpr uintptr_t share_reach_up = 2 * 1024 * 1024;

	struct share_side_state {
		bool tried = false;
		bool ready = false;
		share_work work = nullptr;
		void* context = nullptr;
		volatile int32_t busy = 0;
		volatile int32_t tokens = 0;
		void* signal = nullptr;
		uintptr_t home = 0;
	};

	extern share_pool share_now;

	extern share_side_state share_side_now;

	int32_t share_cores ( );

	void share_start ( );

	int32_t share_hands ( );

	void share_rows ( share_work work, void* context, int32_t total, int32_t smallest = 8 );

	void share_each ( share_work work, void* context, int32_t total );

	void share_run ( share_work work, void* context, int32_t total, int32_t piece );

	void share_copy ( void* to, const void* from, size_t bytes );

	void share_copy_parts ( void* context, int32_t first, int32_t last );

	int32_t share_launch ( share_work work, void* context, int32_t total, int32_t piece );

	void share_join ( int32_t slot );

	bool share_take_one ( share_job& job );

	void share_take ( share_job& job );

	bool share_help ( );

	int32_t share_claim ( );

	void share_post ( share_job& job, share_work work, void* context, int32_t total, int32_t piece, int32_t wake );

	void share_finish ( share_job& job );

	bool share_side ( share_work work, void* context );

	void share_side_wait ( );

	void share_side_loop ( );

	bool share_side_spawn ( );

	void share_side_wake ( );

	void share_side_sleep ( );

	void share_pause ( int32_t round );

	void share_loop ( );

	bool share_spawn ( );

	void share_wake ( int32_t count );

	void share_wait ( );

#if defined ( _WIN32 )
	uint32_t share_main ( void* argument );

	uint32_t share_side_main ( void* argument );
#elif defined ( __APPLE__ )
	void* share_main ( void* argument );

	void* share_side_main ( void* argument );
#else
	void share_main ( void* argument );

	void share_side_main ( void* argument );
#endif
}

#if !defined ( _WIN32 ) && !defined ( __APPLE__ )
extern "C" long share_clone ( long flags, void* stack );
#endif