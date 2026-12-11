#pragma once

#include "draw/surface/surface.h"
#include "studio/workspaces/workspaces.h"

namespace workbench {
	void dock_view ( studio::view_kind kind, draw::rect area );

	void dock_draw ( studio::workspace active, draw::rect area );
}