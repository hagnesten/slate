#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	float hue_gap ( float a, float b );

	float hue_turn ( float delta );

	float smooth_rise ( float from, float to, float value );

	void change_color ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void change_to_color ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void color_balance_hls ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void colorama ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void selective_color ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void broadcast_colors ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void video_limiter ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void color_offset ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void kernel ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void color_neutralizer ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void arbitrary_map ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void basic_correction ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	bool channel_bounds ( const draw::canvas& picture, float black, float white, float* low, float* range );

	void auto_color ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void grading_add ( );
}