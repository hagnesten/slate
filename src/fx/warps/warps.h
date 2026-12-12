#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void polar ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void kaleidoscope ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void tile ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void lens_distortion ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void split_sample ( const draw::canvas& source, float x, float y, float shift_x, float shift_y, float* out );

	void chromatic_aberration ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void rgb_split ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void glitch ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void turbulent_displace ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void transform ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void warps_add ( );
}