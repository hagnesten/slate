#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void warp_source ( int32_t style, float bend, float u1, float v1, float* out );

	void warp_styles ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void optics_compensation ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void pin_matrix ( const float corners [ 4 ] [ 2 ], float* back );

	void pin_corners ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], float corners [ 4 ] [ 2 ] );

	void pin_unbend ( const float corners [ 4 ] [ 2 ], float px, float py, float* out );

	void power_pin ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void power_pin_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void bezier_points ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], float* points );

	void bezier_curve ( const float* a, const float* b, const float* c, const float* d, float t, float* at, float* slope );

	void bezier_solve ( const float* points, float px, float py, float* out );

	void bezier_warp ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void bends_add ( );
}