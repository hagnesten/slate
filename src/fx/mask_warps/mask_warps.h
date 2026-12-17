#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	constexpr int32_t liquify_dabs = 256;

	constexpr int32_t reshape_points = 64;

	void outline_resample ( const draw::outline& from, int32_t count, base::list < float >& out );

	void liquify_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void liquify_shift ( const base::list < float >& table, const float* extra, float px, float py, float* out );

	void liquify ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void liquify_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void reshape_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void reshape_shift ( const base::list < float >& table, const float* extra, float px, float py, float* out );

	void reshape ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void reshape_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void mask_warps_add ( );
}