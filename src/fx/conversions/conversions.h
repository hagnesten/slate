#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	constexpr int32_t profile_steps = 4096;

	constexpr int32_t profile_head = 9;

	int32_t profile_pick ( float value );

	void profile_table ( const float values [ param_room ] [ 4 ], base::list < float >& table );

	float profile_code ( const base::list < float >& table, float value );

	void profile_convert ( const base::list < float >& table, const float* rgb, bool soft, float* out );

	void color_profile ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void color_profile_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void highlight_compression ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void grow_bounds ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void conversions_add ( );
}