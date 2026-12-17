#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	constexpr int32_t focus_taps = 32;

	void depth_plane ( const draw::canvas& picture, float id, const context& when, base::list < float >& table );

	float depth_at ( const base::list < float >& table, int32_t width, int32_t height, int32_t x, int32_t y );

	void id_color ( float id, float* out );

	void channel_extract ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void depth_matte ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void depth_of_field ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void fog_3d ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void id_matte_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table );

	void id_matte ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void identifier ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void first_depth_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void id_matte_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void depths_add ( );
}