#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void gamma ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void channel_mixer ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void shadows_highlights ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void lift_gamma_gain ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void color_replace ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void leave_color ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void bleach_bypass ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void s_curve ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void fade ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	int32_t tones_count ( const draw::canvas& picture, int32_t counts [ 256 ] );

	void auto_levels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void equalize ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void alpha_levels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void invert_alpha ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void unmultiply ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void spill_suppress ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void matte_choke ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void grades_add ( );
}