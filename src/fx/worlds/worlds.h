#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	constexpr int32_t hair_most = 3000;

	constexpr int32_t hair_tile = 32;

	void card_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void card_hit ( const base::list < float >& table, const float* extra, float px, float py, float* out );

	void card_map ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& map );

	void card_dance ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void card_dance_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void polly_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void pixel_polly ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void pixel_polly_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void wave_grid ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	float wave_height ( const base::list < float >& table, const float* extra, float width, float height, float px, float py );

	void wave_world ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void wave_world_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void hair_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void hair_draw ( const base::list < float >& table, const float* extra, float px, float py, float* out );

	void hair ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void hair_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void worlds_add ( );
}