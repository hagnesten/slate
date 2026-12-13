#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	int32_t pick_index ( float value, int32_t most );

	void straight_of ( const float* pixel, float* rgb );

	float channel_pick ( const float* rgb, float alpha, int32_t which );

	bool other_layer ( const draw::canvas& picture, float id, const context& when, draw::canvas& out );

	void arithmetic ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void set_channels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void set_matte ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void channel_combiner ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void layer_blend ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	float calculate ( float a, float b, int32_t mode );

	void calculations ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	float compound ( float a, float b, int32_t mode );

	void compound_arithmetic ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void remove_color_matting ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void channel_math_add ( );
}