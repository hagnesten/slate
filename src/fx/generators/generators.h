#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	constexpr int32_t radio_most = 64;

	constexpr int32_t burst_taps = 32;

	void fractal_color ( const float values [ param_room ] [ 4 ], float px, float py, float width, float height, float* out );

	void fractal ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void light_burst ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void radio_table ( const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table );

	float radio_cover ( const base::list < float >& table, float sides, float px, float py );

	void radio_waves ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void radio_waves_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void threads_shade ( const float values [ param_room ] [ 4 ], float width, float height, float px, float py, float* out );

	void threads ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	bool bucket_alike ( const float* seed, const float* pixel, int32_t selector, float tolerance );

	void bucket_mask ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], base::list < float >& mask );

	void paint_bucket ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void paint_bucket_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void generators_add ( );
}