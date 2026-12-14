#include "workbench/views/viewer_masks/viewer_masks.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/views/viewer_display/viewer_display.h"
#include "workbench/views/viewer_handles/viewer_handles.h"
#include "comp/mask_edit/mask_edit.h"
#include "comp/compose/compose.h"
#include "comp/handles/handles.h"
#include "comp/project/project.h"
#include "actions/registry/registry.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void workbench::viewer_to_layer ( const draw::affine& place, float comp_x, float comp_y, float& x, float& y ) {
	draw::affine inverse;

	x = comp_x;
	y = comp_y;

	if ( draw::affine_invert ( place, inverse ) )
		draw::affine_apply ( inverse, comp_x, comp_y, x, y );
}

void workbench::viewer_layer_screen ( const draw::affine& place, float x, float y, float& sx, float& sy ) {
	float cx = 0.0f;
	float cy = 0.0f;

	draw::affine_apply ( place, x, y, cx, cy );
	sx = viewer_screen_x ( cx );
	sy = viewer_screen_y ( cy );
}

void workbench::viewer_mask_draw ( const draw::affine& place, const comp::bezier& path, bool active, int32_t chosen, int32_t index ) {
	const uint32_t tints [ 4 ] = { 0x3FC8E8, 0xE05AA8, 0x7BD88F, 0xF28C38 };
	draw::surface& target = *studio::stage_now.target;
	draw::color tint = draw::from_hex ( tints [ index % 4 ] );
	draw::color under = draw::color { 0.0f, 0.0f, 0.0f, 0.6f };
	int32_t count = comp::bezier_count ( path );
	int32_t segments = path.closed ? count : count - 1;
	float size = studio::px ( viewer_point_size );

	for ( int32_t i = 0; i < segments && count >= 2; i++ ) {
		float last_x = 0.0f;
		float last_y = 0.0f;

		viewer_layer_screen ( place, path.values [ i * 6 ], path.values [ i * 6 + 1 ], last_x, last_y );

		for ( int32_t k = 1; k <= comp::mask_segment_steps; k++ ) {
			float x = 0.0f;
			float y = 0.0f;
			float sx = 0.0f;
			float sy = 0.0f;

			comp::bezier_point ( path, i, static_cast < float > ( k ) / static_cast < float > ( comp::mask_segment_steps ), x, y );
			viewer_layer_screen ( place, x, y, sx, sy );
			draw::line ( target, last_x, last_y, sx, sy, active ? 1.5f : 1.0f, tint );
			last_x = sx;
			last_y = sy;
		}
	}

	for ( int32_t i = 0; i < count; i++ ) {
		const float* p = path.values.data ( ) + i * 6;
		float sx = 0.0f;
		float sy = 0.0f;

		viewer_layer_screen ( place, p [ 0 ], p [ 1 ], sx, sy );

		if ( active && i == chosen ) {
			for ( int32_t h = 0; h < 2; h++ ) {
				float hx = 0.0f;
				float hy = 0.0f;
				float dx = p [ 2 + h * 2 ];
				float dy = p [ 3 + h * 2 ];

				if ( dx == 0.0f && dy == 0.0f )
					continue;

				viewer_layer_screen ( place, p [ 0 ] + dx, p [ 1 ] + dy, hx, hy );
				draw::line ( target, sx, sy, hx, hy, 1.0f, tint );
				draw::dot ( target, hx, hy, studio::px ( 3.5f ), under );
				draw::dot ( target, hx, hy, studio::px ( 2.5f ), tint );
			}
		}

		draw::rect box { base::round ( sx - size * 0.5f ), base::round ( sy - size * 0.5f ), size, size };

		draw::fill ( target, draw::inset ( box, -1.0f ), under );
		draw::fill ( target, box, active && i == chosen ? tint : draw::color { 0.08f, 0.09f, 0.1f, 1.0f } );
		draw::outline_round ( target, box, 0.0f, 1.0f, tint );
	}
}

void workbench::viewer_masks_draw ( comp::composition& open, const comp::layer& which ) {
	draw::affine place = comp::layer_place ( open, which, open.time );

	for ( int32_t m = 0; m < which.masks.count ( ); m++ ) {
		comp::bezier path;

		comp::mask_points ( which.masks [ m ], open.time, path );
		viewer_mask_draw ( place, path, m == viewer_now.mask_active, viewer_now.point_active, m );
	}
}

bool workbench::viewer_masks ( draw::rect stage, comp::composition& open ) {
	viewer_state& now = viewer_now;
	const studio::pointer& mouse = studio::stage_now.mouse;
	uint64_t id = studio::stage_id ( "viewer_masks" );
	comp::layer* chosen = viewer_selected ( open );
	float comp_x = 0.0f;
	float comp_y = 0.0f;
	bool pen = now.tool == static_cast < int32_t > ( viewer_tool::PEN );

	viewer_comp_point ( mouse.x, mouse.y, comp_x, comp_y );

	if ( mouse.pressed && studio::stage_now.held == 0 && studio::stage_over ( stage ) && now.dragging_guide < 0 && !now.snapshot_shown ) {
		if ( pen && !chosen ) {
			chosen = comp::handle_pick ( open, open.time, comp_x, comp_y );

			if ( chosen )
				comp::project_now.selected = chosen->id;
		}

		if ( !chosen )
			return false;

		draw::affine place = comp::layer_place ( open, *chosen, open.time );
		float det = base::absolute ( place.a * place.d - place.b * place.c );
		float reach = studio::px ( viewer_point_reach ) / base::most ( now.scale, 0.0001f ) / base::most ( base::root ( det ), 0.0001f );
		float lx = 0.0f;
		float ly = 0.0f;
		int32_t layer_number = 0;

		for ( int32_t i = 0; i < open.layers.count ( ); i++ )
			if ( &open.layers [ i ] == chosen )
				layer_number = i + 1;

		viewer_to_layer ( place, comp_x, comp_y, lx, ly );

		for ( int32_t m = chosen->masks.count ( ) - 1; m >= 0 && now.mask_held < 0; m-- ) {
			comp::bezier path;

			comp::mask_points ( chosen->masks [ m ], open.time, path );

			if ( m == now.mask_active && now.point_active >= 0 && now.point_active < comp::bezier_count ( path ) && !pen ) {
				const float* p = path.values.data ( ) + now.point_active * 6;

				for ( int32_t h = 0; h < 2; h++ ) {
					float hx = p [ 0 ] + p [ 2 + h * 2 ];
					float hy = p [ 1 ] + p [ 3 + h * 2 ];

					if ( ( p [ 2 + h * 2 ] != 0.0f || p [ 3 + h * 2 ] != 0.0f ) && ( hx - lx ) * ( hx - lx ) + ( hy - ly ) * ( hy - ly ) <= reach * reach ) {
						now.mask_held = m;
						now.point_held = now.point_active;
						now.part_held = h == 0 ? static_cast < int32_t > ( comp::point_part::IN ) : static_cast < int32_t > ( comp::point_part::OUT );
					}
				}
			}

			int32_t near = now.mask_held < 0 ? comp::bezier_vertex_near ( path, lx, ly, reach ) : -1;
			bool open_pen = !path.closed && chosen->masks [ m ].form.is ( "path" );

			if ( near >= 0 && pen && path.closed ) {
				base::json args;
				base::json result;
				base::writer error;
				base::writer layer;

				layer.number ( layer_number );
				base::json_put ( args, "layer", layer.get ( ) );
				base::json_put ( args, "mask", chosen->masks [ m ].name.get ( ) );
				base::json_put ( args, "index", static_cast < double > ( near + 1 ) );
				actions::registry_call ( "mask_point_remove", args, result, error );
				studio::stage_now.held = id;

				return true;
			}

			if ( near >= 0 && ( !pen || ( open_pen && near != 0 ) ) ) {
				now.mask_held = m;
				now.point_held = near;
				now.part_held = static_cast < int32_t > ( comp::point_part::VERTEX );
			}

			int32_t segment = 0;
			float t = 0.0f;

			if ( now.mask_held < 0 && pen && path.closed && near < 0 && comp::bezier_nearest ( path, lx, ly, reach, segment, t ) ) {
				base::json args;
				base::json result;
				base::writer error;
				base::writer layer;

				layer.number ( layer_number );
				base::json_put ( args, "layer", layer.get ( ) );
				base::json_put ( args, "mask", chosen->masks [ m ].name.get ( ) );
				base::json_put ( args, "segment", static_cast < double > ( segment + 1 ) );
				base::json_put ( args, "t", static_cast < double > ( t ) );
				actions::registry_call ( "mask_point_add", args, result, error );
				now.mask_active = m;
				now.point_active = segment + 1;
				studio::stage_now.held = id;

				return true;
			}
		}

		now.point_marked = false;

		if ( now.mask_held < 0 && pen ) {
			base::json args;
			base::json result;
			base::writer error;
			base::writer layer;

			layer.number ( layer_number );
			base::json_put ( args, "layer", layer.get ( ) );
			base::json_put ( args, "x", static_cast < double > ( lx ) );
			base::json_put ( args, "y", static_cast < double > ( ly ) );
			base::json_put ( args, "reach", static_cast < double > ( reach ) );

			if ( actions::registry_call ( "mask_pen", args, result, error ) ) {
				for ( int32_t m = 0; m < chosen->masks.count ( ); m++ )
					if ( chosen->masks [ m ].name.is ( base::json_text ( result, "mask", "" ) ) )
						now.mask_active = m;

				comp::bezier path;

				comp::mask_points ( chosen->masks [ now.mask_active ], open.time, path );
				now.point_active = path.closed ? 0 : comp::bezier_count ( path ) - 1;

				if ( !path.closed ) {
					now.mask_held = now.mask_active;
					now.point_held = now.point_active;
					now.part_held = static_cast < int32_t > ( comp::point_part::OUT );
					now.point_marked = true;
					comp::history_now.holding++;
				}
			}

			studio::stage_now.held = id;

			return true;
		}

		if ( now.mask_held >= 0 ) {
			now.mask_active = now.mask_held;
			now.point_active = now.point_held;
			studio::stage_now.held = id;
		}
	}

	if ( studio::stage_now.held != id )
		return false;

	if ( now.mask_held >= 0 && chosen && now.mask_held < chosen->masks.count ( ) ) {
		draw::affine place = comp::layer_place ( open, *chosen, open.time );
		float lx = 0.0f;
		float ly = 0.0f;

		viewer_to_layer ( place, comp_x, comp_y, lx, ly );

		if ( mouse.down && !mouse.pressed ) {
			comp::mask& editing = chosen->masks [ now.mask_held ];
			comp::bezier path;

			if ( !now.point_marked ) {
				comp::history_mark ( "Move mask point" );
				comp::history_now.holding++;
				now.point_marked = true;
			}

			comp::mask_points ( editing, open.time, path );
			comp::bezier_set_part ( path, now.point_held, static_cast < comp::point_part > ( now.part_held ), lx, ly, !mouse.alt );
			comp::mask_store ( editing, open.time, path );
			comp::project_now.changes++;
			comp::project_stamp++;
		}
	}

	if ( mouse.released || !mouse.down ) {
		if ( now.point_marked )
			comp::history_now.holding--;

		now.point_marked = false;
		now.mask_held = -1;
		now.point_held = -1;
	}

	return true;
}