#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void simulate_cover ( float* pixel, const float* rgb, float cover );

	void simulate_dot ( draw::canvas& picture, float x, float y, float radius, const float* rgb, float alpha );

	void particles ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void star_burst ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void shatter ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void drizzle ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void caustics ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void ball_action ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void simulate_add ( );
}