#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void posterize_time_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void time_difference_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void time_shaders_add ( );
}