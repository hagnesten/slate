#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void layer_displace_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void environment_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void map_shaders_add ( );
}