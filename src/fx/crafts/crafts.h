#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	float craft_light ( const float* pixel );

	void craft_point ( int32_t column, int32_t row, uint32_t seed, float size, float& x, float& y );

	void craft_nearest ( float x, float y, uint32_t seed, float size, float& point_x, float& point_y, float& first, float& second );

	void craft_lit ( float* pixel, const float* added );

	void bilateral_run ( draw::canvas& picture, int32_t radius, float tolerance );

	void bilateral_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void lens_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void denoise ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void film_grain ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void lens_flare ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void texturize ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void oil_paint ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void crystallize ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void pointillize ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void stained_glass ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void sketch ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void displacement_map ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void glass ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void light_rays ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void light_sweep ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void crafts_add ( );
}