#pragma once

#include "draw/surface/surface.h"
#include "actions/registry/registry.h"

namespace studio {
	constexpr int32_t menu_room = 9;

	struct menus_state {
		int32_t open = -1;
		int32_t shown = -1;
		draw::rect anchor;
		const char* names [ menu_room ] = { };
		int32_t count = 0;
		const char* group = nullptr;
		float group_y = 0.0f;
	};

	extern menus_state menus_now;

	extern const char* const menu_order [ menu_room ];

	void menus_gather ( );

	bool menus_leads ( const actions::action& which );

	float menus_width ( );

	void menus_bar ( draw::rect& room );

	void menus_list ( draw::rect window, const char* name, float seen, bool live );

	void menus_draw ( draw::rect window );
}