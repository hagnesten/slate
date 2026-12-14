#pragma once

#include "draw/surface/surface.h"
#include "draw/icons/icons.h"
#include "studio/widgets/field/field.h"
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
		studio::field_text effects_search;
		uint64_t drag_row = 0;
		bool dragging = false;
		float drag_x = 0.0f;
		float drag_y = 0.0f;
	};

	extern shelf_state shelf_now;

	bool shelf_matches ( const shelf_item& item, const char* search );

	uint64_t shelf_drop_layer ( );

	void shelf_drop ( const shelf_item& item, uint64_t layer );

	void shelf_drag ( uint64_t id, const base::list < shelf_item >& items );

	int32_t shelf_draw ( uint64_t id, draw::rect body, const base::list < shelf_item >& items, draw::icon mark, float& scroll, bool pictures );

	void effects_view ( draw::rect area );

	void templates_view ( draw::rect area );
}