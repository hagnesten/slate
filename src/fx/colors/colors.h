#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void brightness_contrast ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void hue_saturation ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void levels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void exposure ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void invert ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void tint ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void tritone ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void fill ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void posterize ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void threshold ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void black_white ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void color_balance ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void vibrance ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void temperature ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void sepia ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void solarize ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void luma_key ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void color_key ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void colors_add ( );
}