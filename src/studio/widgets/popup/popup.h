#pragma once

#include "draw/surface/surface.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace studio {
	struct popup_state {
		bool open = false;
		uint64_t owner = 0;
		draw::rect anchor;
		base::list < base::text > groups;
		base::list < base::text > items;
		base::list < int32_t > item_groups;
		int32_t group = -1;
		float group_y = 0.0f;
		bool picked = false;
		int32_t picked_item = -1;
	};

	extern popup_state popup_now;

	void popup_open ( uint64_t owner, draw::rect anchor );

	void popup_group ( const char* name );

	void popup_item ( const char* text );

	void popup_close ( );

	bool popup_take ( uint64_t owner, int32_t& item );

	int32_t popup_group_size ( int32_t group );

	void popup_draw ( draw::rect window );
}