#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void pin_canvas ( draw::canvas& picture, const float corners [ 4 ] [ 2 ] );

	void under ( float* top, const float* below );

	void corner_pin ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void basic_3d ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void radial_shadow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void sphere ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void cylinder ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void anaglyph ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void reflection ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void extrude ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void perspective_add ( );
}