#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void control_none ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	kind& control_add ( const char* name, const char* title, const char* about );

	void controls_add ( );
}