#pragma once

#include "fx/catalog/catalog.h"
#include "media/color/cube/cube.h"

namespace fx {
	using look_find = const media::lut* ( * ) ( uint64_t id );

	extern look_find looks_source;

	void lut ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	float curve_at ( const float points [ 5 ], float value );

	void curves ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void looks_add ( );
}