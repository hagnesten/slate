#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void catmull_weights ( float t, float* out );

	void catmull_sample ( const draw::canvas& from, float x, float y, float* out );

	void detail_upscale ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void upscales_add ( );
}