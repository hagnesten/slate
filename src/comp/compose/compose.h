#pragma once

#include "comp/composition/composition.h"
#include "draw/canvas/canvas.h"
#include "draw/path/path.h"

namespace comp {
	const layer* compose_layer ( const composition& in, uint64_t id );

	void layer_value ( const layer& which, const char* name, double time, float* out );

	draw::affine layer_place ( const composition& in, const layer& which, double time, int32_t depth = 0 );

	bool layer_drawn ( const composition& in, const layer& which, double time );

	float layer_opacity ( const layer& which, double time );

	bool layer_outline ( const layer& which, double time, draw::outline& out );

	void compose_layer_onto ( const composition& in, const layer& which, double time, draw::canvas& out, draw::canvas& spare );

	void compose_frame ( const composition& in, double time, draw::canvas& out );
}