#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	extern const char* const lut_shade;

	extern const char* const curves_shade;

	extern const char* const point_curves_shade;

	extern const char* const auto_levels_shade;

	void point_curves_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void lut_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void auto_levels_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void equalize_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void table_shaders_add ( );
}