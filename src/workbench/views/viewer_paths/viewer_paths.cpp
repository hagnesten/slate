#include "workbench/views/viewer_paths/viewer_paths.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/views/viewer_display/viewer_display.h"
#include "workbench/views/viewer_handles/viewer_handles.h"
#include "comp/handles/handles.h"
#include "comp/layer/layer.h"
#include "comp/project/project.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "base/math/math.h"

comp::property* workbench::viewer_path_property ( comp::layer& which ) {
	comp::property* on = comp::layer_property ( which, "position" );

	return on && on->size >= 2 && on->keys.count ( ) >= 2 && on->expression.empty ( ) && !which.deep ? on : nullptr;
}

void workbench::viewer_path_screen ( const draw::affine& parent, const float* value, float& sx, float& sy ) {
	float cx = 0.0f;
	float cy = 0.0f;

	draw::affine_apply ( parent, value [ 0 ], value [ 1 ], cx, cy );
	sx = viewer_screen_x ( cx );
	sy = viewer_screen_y ( cy );
}

void workbench::viewer_paths_draw ( comp::composition& open, comp::layer& which ) {
	comp::property* on = viewer_path_property ( which );

	if ( !on )
		return;

	draw::surface& target = *studio::stage_now.target;
	draw::affine parent = comp::handle_parent ( open, which, open.time );
	draw::color tint = studio::ink ( studio::tone::ACCENT );
	draw::color under = draw::color { 0.0f, 0.0f, 0.0f, 0.6f };
	double first = on->keys [ 0 ].time;
	double last = on->keys.back ( ).time;
	double step = 1.0 / ( open.rate > 0.0 ? open.rate : 30.0 );
	float size = studio::px ( viewer_key_size );
	float before_x = 0.0f;
	float before_y = 0.0f;

	for ( double t = first; t <= last + step * 0.5; t += step ) {
		float value [ 4 ] = { };
		float sx = 0.0f;
		float sy = 0.0f;

		comp::property_at ( *on, base::least ( t, last ), value );
		viewer_path_screen ( parent, value, sx, sy );

		if ( t > first )
			draw::line ( target, before_x, before_y, sx, sy, 1.0f, draw::color { tint.r, tint.g, tint.b, 0.55f } );

		draw::dot ( target, sx, sy, studio::px ( 1.6f ), tint );
		before_x = sx;
		before_y = sy;
	}

	for ( int32_t k = 0; k < on->keys.count ( ); k++ ) {
		const comp::keyframe& key = on->keys [ k ];
		float sx = 0.0f;
		float sy = 0.0f;

		viewer_path_screen ( parent, key.value, sx, sy );

		if ( k == viewer_now.path_active ) {
			const float* sides [ 2 ] = { key.path_in, key.path_out };

			for ( int32_t h = 0; h < 2; h++ ) {
				float spot [ 2 ] = { key.value [ 0 ] + sides [ h ] [ 0 ], key.value [ 1 ] + sides [ h ] [ 1 ] };
				float hx = 0.0f;
				float hy = 0.0f;

				if ( sides [ h ] [ 0 ] == 0.0f && sides [ h ] [ 1 ] == 0.0f )
					continue;

				viewer_path_screen ( parent, spot, hx, hy );
				draw::line ( target, sx, sy, hx, hy, 1.0f, tint );
				draw::dot ( target, hx, hy, studio::px ( 3.5f ), under );
				draw::dot ( target, hx, hy, studio::px ( 2.5f ), tint );
			}
		}

		draw::rect box { base::round ( sx - size * 0.5f ), base::round ( sy - size * 0.5f ), size, size };
		bool now_key = base::absolute ( static_cast < float > ( key.time - open.time ) ) < 0.0001f;

		draw::fill ( target, draw::inset ( box, -1.0f ), under );
		draw::fill ( target, box, k == viewer_now.path_active || now_key ? tint : draw::color { 0.08f, 0.09f, 0.1f, 1.0f } );
		draw::outline_round ( target, box, 0.0f, 1.0f, tint );
	}
}

bool workbench::viewer_paths ( draw::rect stage, comp::composition& open ) {
	viewer_state& now = viewer_now;
	const studio::pointer& mouse = studio::stage_now.mouse;
	uint64_t id = studio::stage_id ( "viewer_paths" );
	comp::layer* chosen = viewer_selected ( open );
	comp::property* on = chosen ? viewer_path_property ( *chosen ) : nullptr;

	if ( !on ) {
		now.path_held = -1;

		return false;
	}

	draw::affine parent = comp::handle_parent ( open, *chosen, open.time );
	float reach = studio::px ( viewer_key_size );

	if ( mouse.pressed && studio::stage_now.held == 0 && studio::stage_over ( stage ) && now.dragging_guide < 0 && !now.snapshot_shown ) {
		for ( int32_t k = 0; k < on->keys.count ( ) && now.path_held < 0; k++ ) {
			const comp::keyframe& key = on->keys [ k ];
			float sx = 0.0f;
			float sy = 0.0f;

			if ( k == now.path_active ) {
				const float* sides [ 2 ] = { key.path_in, key.path_out };

				for ( int32_t h = 0; h < 2; h++ ) {
					float spot [ 2 ] = { key.value [ 0 ] + sides [ h ] [ 0 ], key.value [ 1 ] + sides [ h ] [ 1 ] };

					if ( sides [ h ] [ 0 ] == 0.0f && sides [ h ] [ 1 ] == 0.0f )
						continue;

					viewer_path_screen ( parent, spot, sx, sy );

					if ( base::absolute ( sx - mouse.x ) <= reach && base::absolute ( sy - mouse.y ) <= reach ) {
						now.path_held = k;
						now.path_part = h + 1;
					}
				}
			}

			viewer_path_screen ( parent, key.value, sx, sy );

			if ( now.path_held < 0 && base::absolute ( sx - mouse.x ) <= reach && base::absolute ( sy - mouse.y ) <= reach ) {
				now.path_held = k;
				now.path_part = 0;
			}
		}

		if ( now.path_held < 0 )
			return false;

		float comp_x = 0.0f;
		float comp_y = 0.0f;

		viewer_comp_point ( mouse.x, mouse.y, comp_x, comp_y );
		comp::handle_to_parent ( open, *chosen, open.time, comp_x, comp_y, now.path_from [ 0 ], now.path_from [ 1 ] );
		now.path_start [ 0 ] = on->keys [ now.path_held ].value [ 0 ];
		now.path_start [ 1 ] = on->keys [ now.path_held ].value [ 1 ];
		now.path_active = now.path_held;
		now.path_marked = false;
		studio::stage_now.held = id;
	}

	if ( studio::stage_now.held != id )
		return false;

	if ( now.path_held >= 0 && now.path_held < on->keys.count ( ) && mouse.down && !mouse.pressed ) {
		comp::keyframe& key = on->keys [ now.path_held ];
		float comp_x = 0.0f;
		float comp_y = 0.0f;
		float x = 0.0f;
		float y = 0.0f;

		viewer_comp_point ( mouse.x, mouse.y, comp_x, comp_y );
		comp::handle_to_parent ( open, *chosen, open.time, comp_x, comp_y, x, y );

		if ( !now.path_marked ) {
			comp::history_mark ( now.path_part == 0 ? "Move keyframe" : "Motion path handle" );
			comp::history_now.holding++;
			now.path_marked = true;
		}

		if ( now.path_part == 0 ) {
			float dx = x - now.path_from [ 0 ];
			float dy = y - now.path_from [ 1 ];

			if ( mouse.shift && base::absolute ( dx ) >= base::absolute ( dy ) )
				dy = 0.0f;
			else if ( mouse.shift )
				dx = 0.0f;

			key.value [ 0 ] = now.path_start [ 0 ] + dx;
			key.value [ 1 ] = now.path_start [ 1 ] + dy;
		} else {
			float* own = now.path_part == 1 ? key.path_in : key.path_out;
			float* other = now.path_part == 1 ? key.path_out : key.path_in;

			own [ 0 ] = x - key.value [ 0 ];
			own [ 1 ] = y - key.value [ 1 ];

			if ( !mouse.alt ) {
				other [ 0 ] = -own [ 0 ];
				other [ 1 ] = -own [ 1 ];
			}
		}

		comp::project_now.changes++;
		comp::project_stamp++;
	}

	if ( mouse.released || !mouse.down ) {
		if ( now.path_marked )
			comp::history_now.holding--;

		now.path_marked = false;
		now.path_held = -1;
	}

	return true;
}