#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	constexpr int32_t pulse_steps = 256;

	void pulse_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table );

	float pulse_height ( const base::list < float >& table, float spot );

	void ripple_pulse ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void ripple_pulse_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void griddler ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void bend_source ( const float values [ param_room ] [ 4 ], float width, float height, float qx, float qy, float* out );

	void bend_it ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void bender_source ( const float values [ param_room ] [ 4 ], float width, float height, float qx, float qy, float* out );

	void bender ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void benders_add ( );
}