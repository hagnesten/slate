#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	void extra_over ( float* pixel, const float tint [ 4 ], float cover );

	float extra_light ( const float* pixel );

	void camera_shake ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void jitter_rows ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void pixel_stretch ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void mirror_tile ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void squeeze ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void hue_range_shift ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void channel_swap ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void shadow_tint ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void hatch ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void line_screen ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void neon_edges ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void tiles_shuffle ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void rain ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void snow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void bokeh ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void speed_lines ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void floor_grid ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void frame ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void confetti ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void weave ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void extras_add ( );
}