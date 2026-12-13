#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	extern const char* const brush_strokes_shade;

	extern const char* const compound_blur_shade;

	void brush_strokes_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	bool compound_blur_rounds ( const draw::canvas& picture, const draw::canvas& now, const float values [ param_room ] [ 4 ], const context& when, int32_t round, float* extra, base::list < float >& table );

	void paint_shaders_add ( );
}