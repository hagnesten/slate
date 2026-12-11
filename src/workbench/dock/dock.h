#pragma once

#include "draw/surface/surface.h"
#include "studio/workspaces/workspaces.h"

namespace workbench {
	constexpr float dock_settle = 0.11f;

	void dock_view ( studio::view_kind kind, draw::rect area );

	void dock_draw ( studio::workspace active, draw::rect area );
}