#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	constexpr int32_t smoothie_steps = 256;

	void hex_cell ( float x, float y, float radius, float* out );

	void hex_tile_source ( const float values [ param_room ] [ 4 ], float width, float height, float px, float py, float* out );

	void hex_tile ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	float smoothie_property ( const float* pixel, int32_t property );

	void smoothie_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], base::list < float >& table );

	void mr_smoothie ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void mr_smoothie_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void plastic_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], base::list < float >& table );

	void plastic_light ( const float values [ param_room ] [ 4 ], float* light );

	void plastic ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void plastic_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void stylings_add ( );
}