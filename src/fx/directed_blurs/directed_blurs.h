#pragma once

#include "fx/catalog/catalog.h"
#include "base/writer/writer.h"

namespace fx {
	struct blur_line_state {
		base::list < float > work;
		base::list < float > spare;
		base::list < float > line;
	};

	extern blur_line_state blur_line_now;

	extern base::writer shake_shade_text;

	int32_t blur_reach ( float radius );

	void blur_line ( const float* source, int32_t count, int32_t step, int32_t reach, bool edge, float* out );

	void blur_plane ( float* plane, int32_t width, int32_t height, int32_t channels, int32_t reach_x, int32_t reach_y, bool edge );

	void cross_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	float vector_property ( const float* pixel, int32_t property );

	void vector_field ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& field );

	int32_t vector_taps ( float amount );

	void vector_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void vector_blur_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void shake_luma ( const draw::canvas& from, base::list < float >& out, int32_t& width, int32_t& height );

	float shake_cost ( const base::list < float >& a, const base::list < float >& b, int32_t width, int32_t height, int32_t dx, int32_t dy );

	bool shake_offset ( const base::list < float >& a, const base::list < float >& b, int32_t width, int32_t height, int32_t reach, float* out );

	void shake_plan ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* plan );

	void shake_deblur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void shake_deblur_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void directed_blurs_add ( );
}