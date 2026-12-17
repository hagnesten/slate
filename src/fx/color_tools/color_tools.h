#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	float level_value ( float value, float black, float white, float gamma, float out_black, float out_white );

	void levels_channels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	bool source_picture ( const draw::canvas& picture, const context& when, draw::canvas& out );

	void composite_original ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void composite_original_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	constexpr int32_t link_bins = 4096;

	float link_rank ( const base::list < int32_t >& counts, int32_t total, float part );

	void link_sample ( const draw::canvas& from, int32_t method, float clip, float* out );

	void link_color ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* out );

	void color_link ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void color_link_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void stabilize_area ( const draw::canvas& from, float x, float y, int32_t reach, float* out );

	void stabilize_points ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* now, float* then );

	float stabilize_value ( int32_t method, const float* now, const float* then, int32_t channel, float value );

	void color_stabilizer ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void color_stabilizer_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void color_tools_add ( );
}