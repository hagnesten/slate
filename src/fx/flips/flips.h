#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	float grid_wipe_cover ( const float values [ param_room ] [ 4 ], float width, float height, float px, float py );

	void grid_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void twister_frame ( const float values [ param_room ] [ 4 ], float width, float height, float* frame );

	void twister_back ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, draw::canvas& out );

	void twister ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void twister_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void table_sample ( const base::list < float >& table, int32_t stride, int32_t offset, int32_t width, int32_t height, float x, float y, float* out );

	void warpomatic_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table );

	void warpomatic ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void warpomatic_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void flips_add ( );
}