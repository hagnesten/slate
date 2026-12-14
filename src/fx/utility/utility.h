#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void magnify ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void color_range ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void difference_key ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void hdr_compander ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void overbrights ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void flicker_filter ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void ellipse_ring ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void eyedropper_fill ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void line_sweep ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void jaws_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void utility_add ( );
}