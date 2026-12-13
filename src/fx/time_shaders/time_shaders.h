#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void posterize_time_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void time_difference_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	bool time_echo_rounds ( const draw::canvas& picture, const draw::canvas& now, const float values [ param_room ] [ 4 ], const context& when, int32_t round, float* extra, base::list < float >& table );

	bool time_displacement_rounds ( const draw::canvas& picture, const draw::canvas& now, const float values [ param_room ] [ 4 ], const context& when, int32_t round, float* extra, base::list < float >& table );

	void time_shaders_add ( );
}