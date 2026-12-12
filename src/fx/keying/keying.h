#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void screen_key ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void soften_matte ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void edge_tint ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void keying_add ( );
}