#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	extern const char* const join_shade;

	extern const char* const refine_matte_shade;

	void join_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	bool refine_matte_rounds ( const draw::canvas& picture, const draw::canvas& now, const float values [ param_room ] [ 4 ], const context& when, int32_t round, float* extra, base::list < float >& table );

	extern const char* const match_grain_shade;

	void match_grain_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void matte_shaders_add ( );
}