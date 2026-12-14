#include "workbench/views/viewer_display/viewer_display.h"
#include "workbench/views/viewer/viewer.h"
#include "studio/theme/theme.h"
#include "host/threads/threads.h"
#include "base/math/math.h"

float workbench::viewer_fit_scale ( draw::rect stage, float width, float height, float margin ) {
	float room_w = stage.w - margin * 2.0f;
	float room_h = stage.h - margin * 2.0f;

	if ( room_w <= 0.0f || room_h <= 0.0f || width <= 0.0f || height <= 0.0f )
		return 0.0f;

	return base::least ( room_w / width, room_h / height );
}

draw::rect workbench::viewer_place ( draw::rect stage, const comp::composition& open, float margin ) {
	float width = static_cast < float > ( open.width );
	float height = static_cast < float > ( open.height );
	viewer_state& now = viewer_now;

	if ( now.zoom <= 0.0f ) {
		draw::rect fit = viewer_fit ( stage, width, height, margin );

		now.scale = width > 0.0f ? fit.w / width : 1.0f;
		now.center_x = width * 0.5f;
		now.center_y = height * 0.5f;
		now.canvas = fit;

		return fit;
	}

	if ( now.center_x < 0.0f || now.center_y < 0.0f ) {
		now.center_x = width * 0.5f;
		now.center_y = height * 0.5f;
	}

	now.scale = now.zoom / 100.0f;

	float w = base::round ( width * now.scale );
	float h = base::round ( height * now.scale );
	float x = base::round ( stage.x + stage.w * 0.5f - now.center_x * now.scale );
	float y = base::round ( stage.y + stage.h * 0.5f - now.center_y * now.scale );

	now.canvas = draw::rect { x, y, w, h };

	return now.canvas;
}

float workbench::viewer_zoom_next ( float scale, int32_t way ) {
	float now = scale * 100.0f;

	if ( way > 0 ) {
		for ( float level : viewer_zoom_levels )
			if ( level > now * 1.001f )
				return level;

		return viewer_zoom_levels [ viewer_zoom_count - 1 ];
	}

	for ( int32_t i = viewer_zoom_count - 1; i >= 0; i-- )
		if ( viewer_zoom_levels [ i ] < now * 0.999f )
			return viewer_zoom_levels [ i ];

	return viewer_zoom_levels [ 0 ];
}

void workbench::viewer_zoom_at ( draw::rect stage, const comp::composition& open, float zoom, float x, float y, float margin ) {
	viewer_state& now = viewer_now;
	float comp_x = 0.0f;
	float comp_y = 0.0f;

	viewer_place ( stage, open, margin );
	viewer_comp_point ( x, y, comp_x, comp_y );

	float scale = zoom / 100.0f;

	now.zoom = zoom;
	now.center_x = comp_x - ( x - ( stage.x + stage.w * 0.5f ) ) / scale;
	now.center_y = comp_y - ( y - ( stage.y + stage.h * 0.5f ) ) / scale;
}

void workbench::viewer_comp_point ( float screen_x, float screen_y, float& comp_x, float& comp_y ) {
	float scale = base::most ( viewer_now.scale, 0.0001f );

	comp_x = ( screen_x - viewer_now.canvas.x ) / scale;
	comp_y = ( screen_y - viewer_now.canvas.y ) / scale;
}

float workbench::viewer_screen_x ( float comp_x ) {
	return viewer_now.canvas.x + comp_x * viewer_now.scale;
}

float workbench::viewer_screen_y ( float comp_y ) {
	return viewer_now.canvas.y + comp_y * viewer_now.scale;
}

bool workbench::viewer_plain ( ) {
	return viewer_now.channel == viewer_channel::RGB && viewer_now.exposure == 0.0f && !viewer_now.boundary && !viewer_now.snapshot_shown;
}

void workbench::viewer_display_rows ( void* context, int32_t first, int32_t last ) {
	const viewer_display_job& job = *static_cast < const viewer_display_job* > ( context );
	const draw::canvas& from = *job.from;
	draw::canvas& into = *job.into;
	viewer_channel channel = viewer_now.channel;
	int32_t width = from.width;

	for ( int32_t y = first; y < last; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			int64_t at = ( static_cast < int64_t > ( y ) * width + x ) * 4;
			const float* pixel = from.rgba.data ( ) + at;
			float* out = into.rgba.data ( ) + at;
			float alpha = pixel [ 3 ];
			float rgb [ 3 ] = { pixel [ 0 ] * job.gain, pixel [ 1 ] * job.gain, pixel [ 2 ] * job.gain };

			if ( channel == viewer_channel::RED || channel == viewer_channel::GREEN || channel == viewer_channel::BLUE ) {
				float value = rgb [ static_cast < int32_t > ( channel ) - 1 ];

				rgb [ 0 ] = value;
				rgb [ 1 ] = value;
				rgb [ 2 ] = value;
				alpha = 1.0f;
			} else if ( channel == viewer_channel::ALPHA ) {
				float value = draw::to_linear ( base::clamp ( alpha, 0.0f, 1.0f ) );

				rgb [ 0 ] = value;
				rgb [ 1 ] = value;
				rgb [ 2 ] = value;
				alpha = 1.0f;
			} else if ( channel == viewer_channel::STRAIGHT ) {
				float scale = alpha > 0.000001f ? 1.0f / alpha : 0.0f;

				rgb [ 0 ] *= scale;
				rgb [ 1 ] *= scale;
				rgb [ 2 ] *= scale;
				alpha = 1.0f;
			}

			if ( viewer_now.boundary && pixel [ 3 ] >= 0.5f ) {
				bool edge = false;

				for ( int32_t k = 0; k < 4 && !edge; k++ ) {
					int32_t nx = x + ( k == 0 ? -1 : k == 1 ? 1 : 0 );
					int32_t ny = y + ( k == 2 ? -1 : k == 3 ? 1 : 0 );

					edge = nx < 0 || ny < 0 || nx >= width || ny >= from.height || from.rgba [ ( static_cast < int64_t > ( ny ) * width + nx ) * 4 + 3 ] < 0.5f;
				}

				if ( edge ) {
					rgb [ 0 ] = job.edge [ 0 ];
					rgb [ 1 ] = job.edge [ 1 ];
					rgb [ 2 ] = job.edge [ 2 ];
					alpha = 1.0f;
				}
			}

			out [ 0 ] = rgb [ 0 ];
			out [ 1 ] = rgb [ 1 ];
			out [ 2 ] = rgb [ 2 ];
			out [ 3 ] = alpha;
		}
	}
}

void workbench::viewer_display_build ( const draw::canvas& from ) {
	viewer_display_job job;
	draw::color edge = studio::ink ( studio::tone::ACCENT );

	draw::canvas_size ( viewer_now.display, from.width, from.height );
	job.from = &from;
	job.into = &viewer_now.display;
	job.gain = base::power ( 2.0f, viewer_now.exposure );
	job.edge [ 0 ] = draw::to_linear ( edge.r );
	job.edge [ 1 ] = draw::to_linear ( edge.g );
	job.edge [ 2 ] = draw::to_linear ( edge.b );
	host::share_rows ( viewer_display_rows, &job, from.height );
}