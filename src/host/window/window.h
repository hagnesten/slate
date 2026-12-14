#pragma once

#include "base/types/types.h"

namespace host {
	constexpr int32_t window_hole_room = 64;

	struct window_zone {
		int32_t x = 0;
		int32_t y = 0;
		int32_t w = 0;
		int32_t h = 0;
	};

	constexpr int32_t window_key_room = 32;

	enum class key : int32_t {
		NONE = 0,
		ENTER = 1,
		ESCAPE = 2,
		BACKSPACE = 3,
		REMOVE = 4,
		TAB = 5,
		LEFT = 6,
		RIGHT = 7,
		UP = 8,
		DOWN = 9,
		HOME = 10,
		END = 11,
		SPACE = 32,
		PAGE_UP = 33,
		PAGE_DOWN = 34,
		ZERO = 48,
		A = 65,
		D = 68,
		F = 70,
		N = 78,
		T = 84,
		Y = 89,
		Z = 90,
		F1 = 112,
		F4 = 115
	};

	struct window_key {
		key code = key::NONE;
		uint32_t letter = 0;
		bool ctrl = false;
		bool shift = false;
		bool alt = false;
		bool used = false;
	};

	struct window_input {
		window_key keys [ window_key_room ];
		int32_t key_count = 0;
		int32_t width = 0;
		int32_t height = 0;
		float scale = 1.0f;
		float x = -1.0f;
		float y = -1.0f;
		bool inside = false;
		bool down = false;
		bool pressed = false;
		bool released = false;
		float wheel = 0.0f;
		float wheel_across = 0.0f;
		bool wheel_ctrl = false;
		bool wheel_shift = false;
		bool held_shift = false;
		bool held_ctrl = false;
		bool held_alt = false;
		bool closed = false;
		bool zoomed = false;
	};

	struct window_state {
		void* handle = nullptr;
		window_input input;
		window_zone drag;
		window_zone holes [ window_hole_room ];
		int32_t hole_count = 0;
		void ( *redraw ) ( ) = nullptr;
		int32_t ( *flush ) ( ) = nullptr;
		bool flush_tried = false;
		bool flipping = true;
		uint32_t pending_high = 0;
		bool tracking = false;
		bool drawing = false;
	};

	extern window_state window_now;

	bool window_open ( const char* title, int32_t width, int32_t height );

	bool window_read ( window_input& out, bool wait );

	void window_show ( const uint32_t* pixels, int32_t width, int32_t height );

	void window_vblank ( );

	void window_wait ( double seconds );

	void window_drag ( window_zone zone );

	void window_hole ( window_zone zone );

	void window_minimize ( );

	void window_zoom ( );

	void window_close ( );

	void window_push_key ( key code, uint32_t letter, bool ctrl, bool shift, bool alt );

	bool window_matches ( const uint32_t* pixels, int32_t width, int32_t height );

	int32_t window_edge ( int32_t x, int32_t y );

	bool window_in ( const window_zone& zone, int32_t x, int32_t y );

	intptr_t window_message ( void* window, uint32_t message, uintptr_t wide, intptr_t extra );
}