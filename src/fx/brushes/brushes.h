#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void compound_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void smart_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void color_emboss ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void brush_strokes ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void motion_tile ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void brushes_add ( );
}