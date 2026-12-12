#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void transition_keep ( draw::canvas& picture, int32_t x, int32_t y, float keep );

	void linear_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void radial_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void iris_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void blinds ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void checker_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void dissolve ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void gradient_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void slide ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void barn_doors ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void transitions_add ( );
}