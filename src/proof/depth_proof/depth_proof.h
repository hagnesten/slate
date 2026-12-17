#pragma once

#include "draw/canvas/canvas.h"
#include "fx/catalog/catalog.h"

namespace proof {
	void depth_ramp ( draw::canvas& out );

	bool depth_effects_do_their_jobs ( );
}