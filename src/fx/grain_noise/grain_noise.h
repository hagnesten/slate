#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	uint32_t noise_seed ( const context& when, bool moving, uint32_t offset );

	float noise_signed ( uint32_t x, uint32_t y, uint32_t seed, bool squared );

	void seed_split ( uint32_t seed, float* out );

	uint32_t noise_auto_seed ( const context& when, float speed );

	void noise_alpha ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void noise_hls_with ( draw::canvas& picture, const float values [ param_room ] [ 4 ], uint32_t base, bool squared );

	void noise_hls ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void noise_hls_auto ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void dust_and_scratches ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void curl_noise ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void grain_noise_add ( );
}