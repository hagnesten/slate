#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	constexpr int32_t join_count = 12;

	extern const char* const join_names [ join_count ];

	int32_t join_find ( const char* name );

	void join_pixel ( const draw::canvas& from, int32_t x, int32_t y, float* out );

	void join_mix ( const float* a, const float* b, float t, float* out );

	void join ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void joins_add ( );
}