#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void offset ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void flip ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void mirror ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void wave ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void bulge ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void twirl ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void ripple ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void distort_add ( );
}