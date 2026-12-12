#pragma once

#include "draw/surface/surface.h"
#include "draw/icons/icons.h"
#include "base/list/list.h"

namespace workbench {
	struct shelf_item {
		const char* title = nullptr;
		const char* group = nullptr;
		const char* name = nullptr;
		int32_t mark = 0;
	};

	struct shelf_state {
		float effects_scroll = 0.0f;
		float templates_scroll = 0.0f;
		int32_t wanted = -1;
	};

	extern shelf_state shelf_now;

	int32_t shelf_draw ( uint64_t id, draw::rect body, const base::list < shelf_item >& items, draw::icon mark, float& scroll, bool pictures );

	void effects_view ( draw::rect area );

	void templates_view ( draw::rect area );
}