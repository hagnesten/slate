#pragma once

#include "draw/surface/surface.h"

namespace proof {
	void pointer_carry ( draw::surface& page, float x, float y, float to_x, float to_y, double time );

	bool panels_move_and_resize ( );
}