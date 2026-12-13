#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	float map_weight ( int32_t index, float t );

	void layer_displace ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void mesh_warp ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void environment ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	float grain_level ( const draw::canvas& from, int32_t channel, int32_t radius );

	void match_grain ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void maps_add ( );
}