#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	extern const char* const union_fill_shade;

	void union_table ( const draw::outline& shape, int32_t width, int32_t height, float* extra, base::list < float >& table );

	void union_tint ( const float* encoded_rgba, float opacity, float* extra );

	void stroke_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void audio_spectrum_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void union_shaders_add ( );
}