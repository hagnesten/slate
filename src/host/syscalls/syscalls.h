#pragma once

#include "base/types/types.h"

#if !defined ( _WIN32 )

namespace host {
	constexpr long open_at_here = -100;

#if defined ( __APPLE__ )

	constexpr bool apple_system = true;

	constexpr long call_read = 0;
	constexpr long call_write = 1;
	constexpr long call_close = 3;
	constexpr long call_seek = 8;
	constexpr long call_map = 9;
	constexpr long call_unmap = 11;
	constexpr long call_sleep = 35;
	constexpr long call_socket = 41;
	constexpr long call_connect = 42;
	constexpr long call_pair = 53;
	constexpr long call_wait = 271;
	constexpr long call_clock = 228;
	constexpr long call_exit = 231;
	constexpr long call_open_at = 257;
	constexpr long call_mkdir_at = 258;
	constexpr long call_unlink_at = 263;
	constexpr long call_read_folder = 217;
	constexpr long call_read_at = 17;
	constexpr long call_write_at = 18;
	constexpr long call_stat = 262;
	constexpr long call_random = 318;
	constexpr long call_current_folder = 79;
	constexpr long call_change_folder = 80;
	constexpr long call_rename_at = 264;
	constexpr long call_process_id = 39;
	constexpr int32_t stat_mode_at = 24;
	constexpr int32_t stat_links_at = 16;
	constexpr bool stat_links_wide = true;
	constexpr long open_folder = 0200000;

	long system_call ( long number, long a = 0, long b = 0, long c = 0, long d = 0, long e = 0, long f = 0 );

	long darwin_open_flags ( long linux_flags );

	long darwin_read_folder ( long file, uint8_t* out, long room );

#elif defined ( __x86_64__ )

	constexpr bool apple_system = false;

	constexpr long call_read = 0;
	constexpr long call_write = 1;
	constexpr long call_close = 3;
	constexpr long call_seek = 8;
	constexpr long call_map = 9;
	constexpr long call_unmap = 11;
	constexpr long call_sleep = 35;
	constexpr long call_socket = 41;
	constexpr long call_connect = 42;
	constexpr long call_pair = 53;
	constexpr long call_wait = 271;
	constexpr long call_clock = 228;
	constexpr long call_exit = 231;
	constexpr long call_open_at = 257;
	constexpr long call_mkdir_at = 258;
	constexpr long call_unlink_at = 263;
	constexpr long call_read_folder = 217;
	constexpr long call_read_at = 17;
	constexpr long call_write_at = 18;
	constexpr long call_control = 16;
	constexpr long call_stat = 262;
	constexpr long call_futex = 202;
	constexpr long call_affinity = 204;
	constexpr long call_yield = 24;
	constexpr long call_pipe = 293;
	constexpr long call_clone = 56;
	constexpr long call_duplicate = 292;
	constexpr long call_execute = 59;
	constexpr long call_wait_child = 61;
	constexpr long call_kill = 62;
	constexpr long call_file_flags = 72;
	constexpr long call_read_link = 267;
	constexpr long call_new_session = 112;
	constexpr long call_random = 318;
	constexpr long call_current_folder = 79;
	constexpr long call_change_folder = 80;
	constexpr long call_rename_at = 264;
	constexpr long call_process_id = 39;
	constexpr int32_t stat_mode_at = 24;
	constexpr int32_t stat_links_at = 16;
	constexpr bool stat_links_wide = true;
	constexpr long open_folder = 0200000;

	inline long system_call ( long number, long a = 0, long b = 0, long c = 0, long d = 0, long e = 0, long f = 0 ) {
		long result = 0;
		register long r10 __asm__ ( "r10" ) = d;
		register long r8 __asm__ ( "r8" ) = e;
		register long r9 __asm__ ( "r9" ) = f;

		__asm__ volatile ( "syscall" : "=a" ( result ) : "a" ( number ), "D" ( a ), "S" ( b ), "d" ( c ), "r" ( r10 ), "r" ( r8 ), "r" ( r9 ) : "rcx", "r11", "memory" );

		return result;
	}

#elif defined ( __aarch64__ )

	constexpr bool apple_system = false;

	constexpr long call_mkdir_at = 34;
	constexpr long call_unlink_at = 35;
	constexpr long call_open_at = 56;
	constexpr long call_close = 57;
	constexpr long call_seek = 62;
	constexpr long call_read = 63;
	constexpr long call_write = 64;
	constexpr long call_wait = 73;
	constexpr long call_exit = 94;
	constexpr long call_socket = 198;
	constexpr long call_connect = 203;
	constexpr long call_pair = 199;
	constexpr long call_sleep = 101;
	constexpr long call_clock = 113;
	constexpr long call_unmap = 215;
	constexpr long call_map = 222;
	constexpr long call_read_folder = 61;
	constexpr long call_read_at = 67;
	constexpr long call_write_at = 68;
	constexpr long call_control = 29;
	constexpr long call_stat = 79;
	constexpr long call_futex = 98;
	constexpr long call_affinity = 123;
	constexpr long call_yield = 124;
	constexpr long call_pipe = 59;
	constexpr long call_clone = 220;
	constexpr long call_duplicate = 24;
	constexpr long call_execute = 221;
	constexpr long call_wait_child = 260;
	constexpr long call_kill = 129;
	constexpr long call_file_flags = 25;
	constexpr long call_read_link = 78;
	constexpr long call_new_session = 157;
	constexpr long call_random = 278;
	constexpr long call_current_folder = 17;
	constexpr long call_change_folder = 49;
	constexpr long call_rename_at = 38;
	constexpr long call_process_id = 172;
	constexpr int32_t stat_mode_at = 16;
	constexpr int32_t stat_links_at = 20;
	constexpr bool stat_links_wide = false;
	constexpr long open_folder = 040000;

	inline long system_call ( long number, long a = 0, long b = 0, long c = 0, long d = 0, long e = 0, long f = 0 ) {
		register long x8 __asm__ ( "x8" ) = number;
		register long x0 __asm__ ( "x0" ) = a;
		register long x1 __asm__ ( "x1" ) = b;
		register long x2 __asm__ ( "x2" ) = c;
		register long x3 __asm__ ( "x3" ) = d;
		register long x4 __asm__ ( "x4" ) = e;
		register long x5 __asm__ ( "x5" ) = f;

		__asm__ volatile ( "svc #0" : "+r" ( x0 ) : "r" ( x8 ), "r" ( x1 ), "r" ( x2 ), "r" ( x3 ), "r" ( x4 ), "r" ( x5 ) : "memory" );

		return x0;
	}

#endif
}

#endif