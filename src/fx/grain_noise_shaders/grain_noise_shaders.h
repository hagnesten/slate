#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	extern const char* const noise_hls_shade;

	void noise_seeds_put ( uint32_t base, float* extra );

	void noise_alpha_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void noise_hls_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void noise_hls_auto_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void grain_noise_shaders_add ( );
}