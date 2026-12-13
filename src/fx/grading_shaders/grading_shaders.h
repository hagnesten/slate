#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void auto_color_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void grading_shaders_add ( );
}