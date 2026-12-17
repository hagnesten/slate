#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	constexpr int32_t shutter_bands = 8;

	float shutter_cost ( const base::list < float >& a, const base::list < float >& b, int32_t width, int32_t height, int32_t first, int32_t last, int32_t dx, int32_t dy );

	bool shutter_offset ( const base::list < float >& a, const base::list < float >& b, int32_t width, int32_t height, int32_t first, int32_t last, int32_t reach, float* out );

	void shutter_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table );

	void rolling_shutter ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void rolling_shutter_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void shutters_add ( );
}