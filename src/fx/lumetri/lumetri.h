#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	float lumetri_ease ( float low, float high, float value );

	void lumetri_basic ( const float values [ param_room ] [ 4 ], float* rgb );

	void lumetri_finish ( const float values [ param_room ] [ 4 ], float width, float height, float px, float py, float* rgb );

	void lumetri_color ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void lumetri_add ( );
}