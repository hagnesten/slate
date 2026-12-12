#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void mosaic ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void noise ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void vignette ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void glow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void drop_shadow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void outline ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void emboss ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void find_edges ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void scanlines ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void halftone ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void stylize_add ( );
}