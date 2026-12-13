#pragma once

#include "base/list/list.h"

namespace host {
	struct x11_address {
		uint16_t family = 1;
		char path [ 108 ] = { };
	};

	struct x11_wait {
		int32_t file = 0;
		int16_t wanted = 0;
		int16_t got = 0;
	};

	struct x11_names {
		uint32_t protocols = 0;
		uint32_t delete_window = 0;
		uint32_t frame_hints = 0;
		uint32_t title = 0;
		uint32_t utf8 = 0;
		uint32_t state = 0;
		uint32_t tall = 0;
		uint32_t wide = 0;
		uint32_t move_resize = 0;
		uint32_t change_state = 0;
	};

	struct x11_state {
		long link = -1;
		uint32_t id_base = 0;
		uint32_t id_next = 0;
		uint32_t root = 0;
		uint32_t window = 0;
		uint32_t pen = 0;
		uint8_t depth = 24;
		int32_t request_room = 262140;
		x11_names names;
		base::list < uint8_t > inbox;
		int32_t inbox_at = 0;
		base::list < uint8_t > events;
		int32_t events_at = 0;
		float scale = 1.0f;
		bool zoomed = false;
		uint32_t last_press = 0;
		int32_t key_first = 8;
		int32_t key_last = 255;
		int32_t key_levels = 0;
		base::list < uint32_t > key_names;
	};

	constexpr uint8_t x11_key_press = 2;
	constexpr uint8_t x11_button_press = 4;
	constexpr uint8_t x11_button_release = 5;
	constexpr uint8_t x11_motion = 6;
	constexpr uint8_t x11_enter = 7;
	constexpr uint8_t x11_leave = 8;
	constexpr uint8_t x11_expose = 12;
	constexpr uint8_t x11_configure = 22;
	constexpr uint8_t x11_client_message = 33;

	extern x11_state x11_now;

	void x11_u8 ( base::list < uint8_t >& out, uint32_t value );

	void x11_u16 ( base::list < uint8_t >& out, uint32_t value );

	void x11_u32 ( base::list < uint8_t >& out, uint32_t value );

	void x11_text ( base::list < uint8_t >& out, const char* text, int32_t size );

	uint32_t x11_read16 ( const uint8_t* from );

	uint32_t x11_read32 ( const uint8_t* from );

	bool x11_send ( const void* data, int64_t size );

	bool x11_take ( uint8_t* out, int64_t size );

	bool x11_pull ( bool block );

	bool x11_reply ( base::list < uint8_t >& out );

	bool x11_event ( uint8_t* out );

	bool x11_cookie ( int32_t display, base::list < uint8_t >& out );

	bool x11_handshake ( int32_t display, bool with_cookie );

	bool x11_connect ( );

	uint32_t x11_name ( const char* text );

	void x11_property ( uint32_t property, uint32_t type, int32_t format, const void* data, int32_t count );

	void x11_keys ( );

	uint32_t x11_key_name ( int32_t code, bool shifted );

	float x11_scale ( );

	bool x11_create ( const char* title, int32_t width, int32_t height );

	void x11_message ( uint32_t type, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e );

	void x11_move_resize ( int32_t root_x, int32_t root_y, int32_t direction );

	void x11_put ( const uint32_t* pixels, int32_t width, int32_t height );

	bool x11_peek ( int32_t x, int32_t y, uint32_t& out );

	bool x11_grab ( uint32_t drawable, int32_t& width, int32_t& height, base::list < uint8_t >& rgba );

	void x11_close ( );
}