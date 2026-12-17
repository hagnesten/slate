#pragma once

#include "draw/canvas/canvas.h"
#include "fx/catalog/catalog.h"

namespace proof {
	void sphere_globe ( draw::canvas& out );

	bool sphere_near ( const draw::canvas& a, int32_t ax, int32_t ay, const draw::canvas& b, int32_t bx, int32_t by, float tolerance );

	bool vr_effects_do_their_jobs ( );
}