#pragma once

#include "draw/surface/surface.h"

namespace workbench {
	void timeline_ruler ( draw::rect area, float pixels_per_second, int32_t rate );

	void timeline_playhead ( draw::rect ruler, draw::rect lanes, float x );

	void timeline_view ( draw::rect area );
}