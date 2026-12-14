#pragma once

#include "draw/surface/surface.h"
#include "plugins/plugin_host/plugin_host.h"

namespace workbench {
	struct plugin_view_state {
		int32_t chosen = -1;
		float scroll = 0.0f;
		base::text message;
	};

	extern plugin_view_state plugin_view_now;

	void plugin_view_load ( );

	void plugin_view_row ( draw::rect row, int32_t index, const plugins::plugin_record& record, bool failed );

	void plugin_view_details ( draw::rect area, const plugins::plugin_record& record );

	void plugin_view ( draw::rect area );
}