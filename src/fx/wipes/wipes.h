#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void wipe_fade ( float* pixel, float keep );

	void diamond_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void random_bars ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void wave_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void spiral_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void pixel_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void blur_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void zoom_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void shrink_away ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void card_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void page_turn ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void wipes_add ( );
}