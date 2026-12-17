#pragma once

#include "draw/canvas/canvas.h"
#include "fx/catalog/catalog.h"

namespace proof {
	void key_screen ( draw::canvas& out, const float* subject );

	float key_encoded ( const draw::canvas& from, int32_t x, int32_t y, int32_t channel );

	bool key_effects_do_their_jobs ( );
}