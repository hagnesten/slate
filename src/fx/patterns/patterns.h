#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void fractal_noise ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void stripes ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void dots ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void cells ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void circle ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void four_color ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void patterns_add ( );
}