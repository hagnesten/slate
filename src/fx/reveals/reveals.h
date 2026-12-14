#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void split_open ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void light_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void radial_scale_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void scale_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void block_load ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	float glass_light ( const draw::canvas& source, int32_t x, int32_t y );

	void glass_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void burn_film ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void smear ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void flow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void reveals_add ( );
}