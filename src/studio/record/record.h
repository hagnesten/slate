#pragma once

#include "draw/surface/surface.h"
#include "media/images/gif/gif.h"
#include "host/window/window.h"

namespace studio {
	struct record_state {
		media::gif_writer film;
		draw::surface page;
		draw::surface shown;
		float x = 0.0f;
		float y = 0.0f;
		double time = 0.0;
		int32_t width = 0;
		int32_t height = 0;
	};

	extern record_state record_now;

	void record_begin ( int32_t width, int32_t height );

	void record_cursor ( draw::surface& target, float x, float y );

	void record_step ( bool down, bool pressed, bool released );

	void record_hold ( int32_t frames );

	void record_move ( float x, float y, int32_t frames );

	void record_click ( );

	void record_drag ( float x, float y, int32_t frames );

	void record_key ( host::key code, uint32_t letter, bool ctrl );

	void record_type ( const char* text );

	void record_tool ( const char* name, const char* arguments );

	float record_menu_x ( const char* name );

	bool record_save ( const char* path );

	bool record_demo ( const char* name, const char* path );
}