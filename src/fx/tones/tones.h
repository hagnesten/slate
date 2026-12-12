#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void tone_blend ( float rgb [ 3 ], const float made [ 3 ], float amount );

	void night_vision ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void cross_process ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void teal_orange ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void duotone ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void film_negative ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void infrared ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void cyanotype ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void two_strip ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void pastel ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void four_shade ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void luma_invert ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void zone_saturation ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void dehaze ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void log_convert ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void tone_map ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void color_blind ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void tones_add ( );
}