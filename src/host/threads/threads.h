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

	struct share_pool {
		bool started = false;
		int32_t limit = 0;
		int32_t workers = 0;
		share_work work = nullptr;
		void* context = nullptr;
		int32_t total = 0;
		int32_t piece = 1;
		int32_t pieces = 0;
		volatile int32_t next = 0;
		volatile int32_t left = 0;
		volatile int32_t tokens = 0;
		volatile int32_t busy = 0;
		void* signal = nullptr;
	};

	extern share_pool share_now;

	int32_t share_cores ( );

	void share_start ( );

	int32_t share_hands ( );

	void share_rows ( share_work work, void* context, int32_t total, int32_t smallest = 8 );

	void share_each ( share_work work, void* context, int32_t total );

	void share_run ( share_work work, void* context, int32_t total, int32_t piece );

	void share_copy ( void* to, const void* from, size_t bytes );

	void share_copy_parts ( void* context, int32_t first, int32_t last );

	bool share_launch ( share_work work, void* context, int32_t total, int32_t piece );

	void share_join ( );

	void share_take ( );

	void share_pause ( int32_t round );

	void share_loop ( );

	bool share_spawn ( );

	void share_wake ( int32_t count );

	void share_wait ( );

#if defined ( _WIN32 )
	uint32_t share_main ( void* argument );
#elif defined ( __APPLE__ )
	void* share_main ( void* argument );
#else
	void share_main ( void* argument );
#endif
}

#if !defined ( _WIN32 ) && !defined ( __APPLE__ )
extern "C" long share_clone ( long flags, void* stack );
#endif