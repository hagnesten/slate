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

	struct window_input {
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
		bool tracking = false;
		bool drawing = false;
	};

	extern window_state window_now;

	bool window_open ( const char* title, int32_t width, int32_t height );

	bool window_read ( window_input& out, bool wait );

	void window_show ( const uint32_t* pixels, int32_t width, int32_t height );

	void window_drag ( window_zone zone );

	void window_hole ( window_zone zone );

	void window_minimize ( );

	void window_zoom ( );

	void window_close ( );

	bool window_matches ( const uint32_t* pixels, int32_t width, int32_t height );

	int32_t window_edge ( int32_t x, int32_t y );

	bool window_in ( const window_zone& zone, int32_t x, int32_t y );

	intptr_t window_message ( void* window, uint32_t message, uintptr_t wide, intptr_t extra );
}