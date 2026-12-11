#pragma once

#include "draw/surface/surface.h"

namespace studio {
	constexpr int32_t menu_room = 9;

	struct menus_state {
		int32_t open = -1;
		draw::rect anchor;
		const char* names [ menu_room ] = { };
		int32_t count = 0;
	};

	extern menus_state menus_now;

	extern const char* const menu_order [ menu_room ];

	void menus_gather ( );

	float menus_width ( );

	void menus_bar ( draw::rect& room );

	void menus_draw ( draw::rect window );
}