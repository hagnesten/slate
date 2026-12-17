#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	constexpr int32_t bolt_segments = 600;

	float bolt_random ( uint32_t index, uint32_t salt, float seed );

	void bolt_add ( base::list < float >& table, float ax, float ay, float bx, float by, float amplitude, int32_t depth, float fork, float seed, float width, int32_t branch_depth );

	float bolt_light ( const base::list < float >& table, float core, float glow, float px, float py, float* glow_out );

	void bolt_draw ( draw::canvas& picture, const base::list < float >& table, float core, float glow, const float* core_rgb, const float* glow_rgb );

	void beam ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void lightning_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table );

	void lightning ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void lightning_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void advanced_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table );

	void advanced_lightning ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void advanced_lightning_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void bolts_add ( );
}