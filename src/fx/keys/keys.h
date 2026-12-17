#pragma once

#include "fx/catalog/catalog.h"
#include "base/writer/writer.h"

namespace fx {
	constexpr int32_t inner_outer_points = 256;

	extern base::writer keylight_shade_text;

	float linear_key_match ( const float* rgb, const float* key, int32_t mode, float tolerance, float softness );

	void linear_color_key ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void spill_fix ( const float values [ param_room ] [ 4 ], float* rgb );

	void spill_suppressor ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void wire_frame ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, draw::canvas& out );

	void wire_removal ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void wire_removal_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void difference_planes ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table );

	void difference_matte ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void difference_matte_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void outline_nearest ( const base::list < float >& points, float px, float py, float* out );

	void inner_outer_alpha ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table );

	void inner_outer_key ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void inner_outer_key_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void cleaner_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table );

	void key_cleaner ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void key_cleaner_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void keylight_matte ( const float values [ param_room ] [ 4 ], const float* pixel, float* out );

	void plane_extreme ( base::list < float >& plane, int32_t width, int32_t height, int32_t reach, bool across, bool most );

	void keylight ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void keys_add ( );
}