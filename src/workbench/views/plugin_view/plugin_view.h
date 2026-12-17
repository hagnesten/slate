#pragma once

#include "draw/surface/surface.h"
#include "plugins/plugin_host/plugin_host.h"

namespace workbench {
	constexpr int32_t plugin_row_loaded = 0;

	constexpr int32_t plugin_row_failed = 1;

	constexpr int32_t plugin_row_skipped = 2;

	struct plugin_view_state {
		int32_t chosen = -1;
		float scroll = 0.0f;
		base::text message;
		bool trouble = false;
	};

	extern plugin_view_state plugin_view_now;

	void plugin_view_load ( );

	void plugin_view_reload ( );

	void plugin_view_row ( draw::rect row, int32_t index, const plugins::plugin_record& record, int32_t kind );

	void plugin_view_details ( draw::rect area, const plugins::plugin_record& record );

	void plugin_view ( draw::rect area );
}