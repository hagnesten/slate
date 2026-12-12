#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void shift_channels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void minimax ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void alpha_from_luma ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void channel_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void solid_composite ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void hue_key ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void extract ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void hue_cycle ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void thermal ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void photo_filter ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void white_balance ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void split_tone ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void luma_contrast ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void clamp_levels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void gamma_channels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void gain_channels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void threshold_color ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void channels_add ( );
}