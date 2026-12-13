#pragma once

#include "draw/surface/surface.h"

namespace proof {
	void pointer_move ( draw::surface& page, float x, float y, float to_x, float to_y, double time );

	bool point_curves_grade_by_hand ( );
}