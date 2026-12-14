#pragma once

#include "comp/composition/composition.h"
#include "draw/surface/surface.h"
#include "draw/canvas/canvas.h"

namespace workbench {
	float viewer_fit_scale ( draw::rect stage, float width, float height, float margin );

	draw::rect viewer_place ( draw::rect stage, const comp::composition& open, float margin );

	float viewer_zoom_next ( float scale, int32_t way );

	void viewer_zoom_at ( draw::rect stage, const comp::composition& open, float zoom, float x, float y, float margin );

	void viewer_comp_point ( float screen_x, float screen_y, float& comp_x, float& comp_y );

	float viewer_screen_x ( float comp_x );

	float viewer_screen_y ( float comp_y );

	bool viewer_plain ( );

	void viewer_display_build ( const draw::canvas& from );

	void viewer_display_rows ( void* context, int32_t first, int32_t last );

	struct viewer_display_job {
		const draw::canvas* from = nullptr;
		draw::canvas* into = nullptr;
		float gain = 1.0f;
		float edge [ 3 ] = { };
	};
}