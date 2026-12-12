#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void zoom_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void spin_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void unsharp_mask ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void tilt_shift ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void median ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void high_pass ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void dither ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void long_shadow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void inner_shadow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void bevel ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void cartoon ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void strobe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void roughen_edges ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void finishes_add ( );
}