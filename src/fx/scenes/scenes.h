#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void vhs ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void crt ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void light_leak ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void spotlight ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void edge_fade ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void shear ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void mirror_four ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void block_displace ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void scatter ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void engrave ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void color_vignette ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void crop ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void color_bars ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void plasma ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void sunburst ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void rings ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void starfield ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void spiral ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void gradient_three ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void scenes_add ( );
}