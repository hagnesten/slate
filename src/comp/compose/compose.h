#pragma once

#include "comp/composition/composition.h"
#include "draw/canvas/canvas.h"

namespace comp {
	const layer* compose_layer ( const composition& in, uint64_t id );

	draw::affine layer_place ( const composition& in, const layer& which, double time, int32_t depth = 0 );

	bool layer_drawn ( const composition& in, const layer& which, double time );

	float layer_opacity ( const layer& which, double time );

	void compose_frame ( const composition& in, double time, draw::canvas& out );
}