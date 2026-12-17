#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	constexpr int32_t mercury_most = 64;

	constexpr int32_t foam_most = 128;

	constexpr int32_t playground_most = 2000;

	void mercury_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void mercury_shade ( const base::list < float >& table, const float* extra, float px, float py, float* out );

	void mr_mercury ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void mr_mercury_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void foam_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void foam ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void foam_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void playground_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void dots_draw ( draw::canvas& picture, const base::list < float >& table, const float* rgb );

	void particle_playground ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void particle_playground_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void world_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void particle_world_3d ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void particle_world_3d_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void swarms_add ( );
}