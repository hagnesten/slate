#pragma once

#include "draw/surface/surface.h"
#include "base/text/text.h"

namespace workbench {
	struct plugin_panel_view_state {
		int32_t chosen = 0;
		base::text message;
	};

	extern plugin_panel_view_state plugin_panel_view_now;

	void plugin_panel_view ( draw::rect area );
}