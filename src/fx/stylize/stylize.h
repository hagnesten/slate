#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	struct glow_job {
		draw::canvas* picture = nullptr;
		draw::canvas* bright = nullptr;
		float level = 0.0f;
		float strength = 0.0f;
		int32_t x0 = 0;
		int32_t x1 = 0;
		int32_t y0 = 0;
	};

	struct glow_state {
		draw::canvas bright;
		draw::box used;
	};

	extern glow_state glow_now;

	struct shadow_state {
		draw::canvas shade;
		int32_t x0 = 0;
		int32_t y0 = 0;
		int32_t x1 = 0;
		int32_t y1 = 0;
	};

	extern shadow_state shadow_now;

	void glow_pick_rows ( void* context, int32_t first, int32_t last );

	void glow_add_rows ( void* context, int32_t first, int32_t last );

	void mosaic ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void noise ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void vignette ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void glow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void drop_shadow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void outline ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void emboss ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void find_edges ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void scanlines ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void halftone ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void stylize_add ( );
}