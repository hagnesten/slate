#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	constexpr int32_t write_on_dabs = 512;

	constexpr int32_t contour_step = 2;

	extern const char* const drawn_shade;

	void drawn_fill ( draw::canvas& picture, const draw::outline& shape, const float* color, float opacity, bool alone, uint32_t seed );

	void drawn_prepare ( const draw::canvas& picture, const draw::outline& shape, const float* color, float opacity, bool alone, float* extra, base::list < float >& table );

	void scribble_path ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, draw::outline& out );

	void scribble ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void scribble_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void contour_rings ( const draw::canvas& picture, float level, draw::outline& out );

	void vegas_path ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, draw::outline& out );

	void vegas ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void vegas_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void waveform_path ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, draw::outline& out );

	void audio_waveform ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void audio_waveform_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void brush_dabs ( const draw::canvas& picture, int32_t setting, float spacing, float length, const context& when, base::list < float >& table );

	float write_on_cover ( const base::list < float >& table, int32_t count, float radius, float hardness, float opacity, float px, float py );

	void write_on ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void write_on_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void glue_field ( const base::list < float >& table, int32_t count, float radius, float px, float py, float* out );

	void glue_light ( const float values [ param_room ] [ 4 ], float* light );

	void glue_gun ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void glue_gun_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void scribbles_add ( );
}