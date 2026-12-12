#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void gaussian_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void box_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void directional_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void sharpen ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void blurs_add ( );
}