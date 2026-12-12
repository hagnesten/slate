#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void gradient ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void radial_gradient ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void checkerboard ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void grid ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void generate_add ( );
}