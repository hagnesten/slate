#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void time_echo ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void posterize_time ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void time_difference ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void time_displacement ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void time_add ( );
}