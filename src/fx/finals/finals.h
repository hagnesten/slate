#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void final_mix ( float* pixel, const float tint [ 4 ], float cover );

	void final_tint ( const float* color, float out [ 4 ] );

	void hexagons ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void triangles ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void waves ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void zigzag ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void nested_squares ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void gradient_bars ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void noise_bars ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void scan_sweep ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void spotlights ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void bubbles ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void meter_bars ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void dot_wave ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void plus_grid ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void pinch ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void rotate_tiles ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void slices ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void wobble ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void gradient_overlay ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void flash ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void show_channel ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void level_bands ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void led_dots ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void block_shimmer ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void finals_add ( );
}