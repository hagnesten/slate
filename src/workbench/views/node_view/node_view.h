#pragma once

#include "draw/surface/surface.h"
#include "comp/nodes/nodes.h"

namespace workbench {
	struct node_view_state {
		float scroll = 0.0f;
		bool overflow = false;
		int32_t drawn = 0;
	};

	extern node_view_state node_view_now;

	draw::rect node_box ( const comp::node_graph& graph, int32_t index, draw::rect body );

	void node_link_draw ( draw::rect from, draw::rect to, comp::link_kind kind );

	void node_card ( const comp::node_item& item, draw::rect box, bool chosen, uint64_t id );

	void node_view ( draw::rect area );
}