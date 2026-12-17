#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	float turbulent_value ( const float values [ param_room ] [ 4 ], float width, float height, float px, float py );

	void turbulent_noise ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void turbulence_add ( );
}