#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void stroke_path ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	bool spectrum_levels ( const context& when, int32_t bands, float top, base::list < float >& out );

	void audio_spectrum ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void strokes_add ( );
}