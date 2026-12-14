#include "workbench/views/viewer_handles/viewer_handles.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/views/viewer_display/viewer_display.h"
#include "workbench/views/viewer_masks/viewer_masks.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "comp/snap/snap.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "base/math/math.h"

comp::layer* workbench::viewer_selected ( comp::composition& open ) {
	for ( comp::layer& each : open.layers )
		if ( each.id == comp::project_now.selected && comp::handle_able ( each ) && comp::layer_drawn ( open, each, open.time ) )
			return &each;

	return nullptr;
}

void workbench::viewer_handles_draw ( comp::composition& open, const comp::layer& which ) {
	draw::surface& target = *studio::stage_now.target;
	draw::affine place = comp::layer_place ( open, which, open.time );
	draw::color tint = studio::ink ( studio::tone::ACCENT );
	draw::color under = draw::color { 0.0f, 0.0f, 0.0f, 0.6f };
	const comp::handle_kind corners [ 4 ] = { comp::handle_kind::TOP_LEFT, comp::handle_kind::TOP_RIGHT, comp::handle_kind::BOTTOM_RIGHT, comp::handle_kind::BOTTOM_LEFT };
	float sx [ 4 ];
	float sy [ 4 ];

	for ( int32_t i = 0; i < 4; i++ ) {
		float lx = 0.0f;
		float ly = 0.0f;
		float cx = 0.0f;
		float cy = 0.0f;

		comp::handle_spot ( open, which, open.time, corners [ i ], lx, ly );
		draw::affine_apply ( place, lx, ly, cx, cy );
		sx [ i ] = viewer_screen_x ( cx );
		sy [ i ] = viewer_screen_y ( cy );
	}

	for ( int32_t i = 0; i < 4; i++ )
		draw::line ( target, sx [ i ], sy [ i ], sx [ ( i + 1 ) % 4 ], sy [ ( i + 1 ) % 4 ], 1.0f, tint );

	float size = studio::px ( viewer_handle_size );

	for ( int32_t k = static_cast < int32_t > ( comp::handle_kind::TOP_LEFT ); k < comp::handle_count; k++ ) {
		float lx = 0.0f;
		float ly = 0.0f;
		float cx = 0.0f;
		float cy = 0.0f;

		comp::handle_spot ( open, which, open.time, static_cast < comp::handle_kind > ( k ), lx, ly );
		draw::affine_apply ( place, lx, ly, cx, cy );

		draw::rect box { base::round ( viewer_screen_x ( cx ) - size * 0.5f ), base::round ( viewer_screen_y ( cy ) - size * 0.5f ), size, size };

		draw::fill ( target, draw::inset ( box, -1.0f ), under );
		draw::fill ( target, box, tint );
	}

	float anchor [ 4 ] = { };
	float ax = 0.0f;
	float ay = 0.0f;

	comp::layer_value ( open, which, "anchor", open.time, anchor );
	draw::affine_apply ( place, anchor [ 0 ], anchor [ 1 ], ax, ay );

	float x = base::round ( viewer_screen_x ( ax ) ) + 0.5f;
	float y = base::round ( viewer_screen_y ( ay ) ) + 0.5f;
	float arm = studio::px ( 9.0f );

	draw::ring ( target, x, y, studio::px ( 5.0f ), 2.5f, under );
	draw::ring ( target, x, y, studio::px ( 5.0f ), 1.2f, tint );
	draw::line ( target, x - arm, y, x - studio::px ( 5.0f ), y, 1.0f, tint );
	draw::line ( target, x + studio::px ( 5.0f ), y, x + arm, y, 1.0f, tint );
	draw::line ( target, x, y - arm, x, y - studio::px ( 5.0f ), 1.0f, tint );
	draw::line ( target, x, y + studio::px ( 5.0f ), x, y + arm, 1.0f, tint );
}

bool workbench::viewer_handles ( draw::rect stage, comp::composition& open ) {
	viewer_state& now = viewer_now;
	const studio::pointer& mouse = studio::stage_now.mouse;
	uint64_t id = studio::stage_id ( "viewer_handles" );
	float scale = base::most ( now.scale, 0.0001f );
	float comp_x = 0.0f;
	float comp_y = 0.0f;
	comp::layer* chosen = viewer_selected ( open );

	viewer_comp_point ( mouse.x, mouse.y, comp_x, comp_y );

	if ( mouse.pressed && studio::stage_now.held == 0 && studio::stage_over ( stage ) && now.dragging_guide < 0 && !now.snapshot_shown ) {
		bool turning = now.tool == static_cast < int32_t > ( viewer_tool::ROTATE );
		bool pinning = now.tool == static_cast < int32_t > ( viewer_tool::ANCHOR );
		bool forced = ( turning || pinning ) && chosen;
		comp::handle_kind kind = chosen ? comp::handle_hit ( open, *chosen, open.time, comp_x, comp_y, studio::px ( viewer_handle_reach ) / scale, studio::px ( viewer_turn_reach ) / scale ) : comp::handle_kind::NONE;

		if ( !forced && ( kind == comp::handle_kind::NONE || ( kind == comp::handle_kind::ROTATE && comp::handle_pick ( open, open.time, comp_x, comp_y ) ) ) ) {
			comp::layer* picked = comp::handle_pick ( open, open.time, comp_x, comp_y );

			if ( picked ) {
				chosen = picked;
				kind = comp::handle_kind::MOVE;
				comp::project_now.selected = picked->id;
			} else if ( kind == comp::handle_kind::NONE ) {
				if ( now.zoom <= 0.0f )
					comp::project_now.selected = 0;

				chosen = nullptr;
			}
		}

		if ( ( turning || pinning ) && !chosen ) {
			comp::layer* picked = comp::handle_pick ( open, open.time, comp_x, comp_y );

			if ( picked ) {
				chosen = picked;
				comp::project_now.selected = picked->id;
			}
		}

		if ( chosen && ( turning || pinning ) )
			kind = turning ? comp::handle_kind::ROTATE : comp::handle_kind::ANCHOR;

		if ( chosen && kind != comp::handle_kind::NONE ) {
			if ( mouse.alt && kind == comp::handle_kind::MOVE )
				kind = comp::handle_kind::ANCHOR;

			studio::stage_now.held = id;
			now.grabbed = kind;
			now.grabbed_layer = chosen->id;
			now.grab_x = comp_x;
			now.grab_y = comp_y;
			now.grab_marked = false;
			comp::grip_read ( open, *chosen, open.time, now.grab_start );
			comp::layer_bounds ( open, *chosen, open.time, now.grab_box );
		}
	}

	bool claimed = studio::stage_now.held == id;

	if ( claimed && now.grabbed != comp::handle_kind::NONE ) {
		comp::layer* moving = nullptr;

		for ( comp::layer& each : open.layers )
			if ( each.id == now.grabbed_layer )
				moving = &each;

		if ( moving && mouse.down && ( comp_x != now.grab_x || comp_y != now.grab_y ) ) {
			comp::grip moved;

			if ( !now.grab_marked ) {
				comp::history_mark ( comp::handle_names [ static_cast < int32_t > ( now.grabbed ) ] );
				comp::history_now.holding++;
				now.grab_marked = true;
			}

			float to_x = comp_x;
			float to_y = comp_y;

			now.snap_x = -1.0f;
			now.snap_y = -1.0f;

			if ( now.grabbed == comp::handle_kind::MOVE && now.snap != mouse.ctrl ) {
				base::list < float > xs;
				base::list < float > ys;
				float box [ 4 ] = { now.grab_box [ 0 ] + comp_x - now.grab_x, now.grab_box [ 1 ] + comp_y - now.grab_y, now.grab_box [ 2 ] + comp_x - now.grab_x, now.grab_box [ 3 ] + comp_y - now.grab_y };

				comp::snap_targets ( open, moving->id, open.time, now.guides_x, now.guides_y, xs, ys );

				comp::snap_result snapped = comp::snap_box ( box, xs, ys, studio::px ( viewer_snap_reach ) / scale );

				if ( snapped.hit_x ) {
					to_x += snapped.dx;
					now.snap_x = snapped.line_x;
				}

				if ( snapped.hit_y ) {
					to_y += snapped.dy;
					now.snap_y = snapped.line_y;
				}
			}

			comp::handle_move ( open, *moving, open.time, now.grab_start, now.grabbed, now.grab_x, now.grab_y, to_x, to_y, mouse.shift, moved );
			comp::grip_write ( open, *moving, moved );
			comp::project_now.changes++;
			comp::project_stamp++;
		}

		if ( mouse.released || !mouse.down ) {
			if ( now.grab_marked )
				comp::history_now.holding--;

			now.grab_marked = false;
			now.grabbed = comp::handle_kind::NONE;
			now.snap_x = -1.0f;
			now.snap_y = -1.0f;
		}
	}

	return claimed;
}