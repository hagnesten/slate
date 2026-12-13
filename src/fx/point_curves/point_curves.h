#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	constexpr int32_t curve_points = 4;

	constexpr int32_t curve_steps = 256;

	struct curve_knot {
		float x = 0.0f;
		float y = 0.0f;
	};

	int32_t curve_knots ( const float* pairs, curve_knot* out );

	void curve_table ( const float* pairs, float* table );

	float curve_lookup ( const float* table, float value );

	void point_curves ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void point_curves_add ( );
}