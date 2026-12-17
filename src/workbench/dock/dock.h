#pragma once

#include "draw/surface/surface.h"
#include "studio/workspaces/workspaces.h"

namespace workbench {
	constexpr float dock_settle = 0.11f;

	constexpr float dock_side_least = 160.0f;

	constexpr float dock_bottom_least = 0.15f;

	constexpr float dock_bottom_most = 0.7f;

	struct dock_state {
		int32_t moving = -1;
		int32_t aiming = -1;
		bool travelling = false;
		float from_x = 0.0f;
		float from_y = 0.0f;
	};

	extern dock_state dock_now;

	float dock_units ( float pixels, float most );

	void dock_view ( studio::view_kind kind, draw::rect area );

	void dock_grips ( studio::workspace_plan& plan, draw::rect whole, draw::rect west, draw::rect east, draw::rect low, float most_side );

	void dock_aim_rest ( int32_t keep );

	void dock_moves ( studio::workspace active, const draw::rect* slots );

	void dock_draw ( studio::workspace active, draw::rect area );
}