#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void layer_table ( const draw::canvas& picture, float id, const context& when, float* extra, base::list < float >& table );

	void first_layer_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void second_layer_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void channel_math_shaders_add ( );
}