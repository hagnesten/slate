#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	int32_t force_samples ( const float values [ param_room ] [ 4 ] );

	double force_moment ( const float values [ param_room ] [ 4 ], const context& when, int32_t index );

	int32_t wide_samples ( const float values [ param_room ] [ 4 ] );

	double wide_moment ( const float values [ param_room ] [ 4 ], const context& when, int32_t index );

	void moment_frame ( const draw::canvas& picture, const context& when, double at, draw::canvas& out );

	void force_motion_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	bool force_motion_blur_rounds ( const draw::canvas& picture, const draw::canvas& now, const float values [ param_room ] [ 4 ], const context& when, int32_t round, float* extra, base::list < float >& table );

	void wide_time ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	bool wide_time_rounds ( const draw::canvas& picture, const draw::canvas& now, const float values [ param_room ] [ 4 ], const context& when, int32_t round, float* extra, base::list < float >& table );

	void pixel_vectors ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table );

	void pixel_motion_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void pixel_motion_blur_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void timewarp_frame ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, draw::canvas& out );

	void timewarp ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void timewarp_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void time_blurs_add ( );
}