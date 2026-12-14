#include "workbench/views/viewer_panes/viewer_panes.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/preview/preview.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "comp/look/look.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "studio/widgets/label/label.h"
#include "draw/strokes/strokes.h"
#include "base/math/math.h"

draw::rect workbench::viewer_pane_rect ( draw::rect stage, int32_t layout, int32_t index ) {
	float gap = studio::px ( 2.0f );

	if ( layout == 2 ) {
		float half = base::floor ( ( stage.w - gap ) * 0.5f );

		return index == 0 ? draw::rect { stage.x, stage.y, half, stage.h } : draw::rect { stage.x + half + gap, stage.y, stage.w - half - gap, stage.h };
	}

	if ( layout == 4 ) {
		float half_w = base::floor ( ( stage.w - gap ) * 0.5f );
		float half_h = base::floor ( ( stage.h - gap ) * 0.5f );
		float x = index % 2 == 0 ? stage.x : stage.x + half_w + gap;
		float y = index / 2 == 0 ? stage.y : stage.y + half_h + gap;

		return draw::rect { x, y, index % 2 == 0 ? half_w : stage.w - half_w - gap, index / 2 == 0 ? half_h : stage.h - half_h - gap };
	}

	return stage;
}

void workbench::viewer_pane_title ( draw::rect pane, comp::look_kind view, bool active ) {
	const char* title = comp::look_titles [ static_cast < int32_t > ( view ) ];
	float wide = studio::label_width ( title, draw::type_role::SMALL ) + studio::px ( 16.0f );
	draw::rect chip { pane.x + studio::px ( 6.0f ), pane.y + studio::px ( 6.0f ), wide, studio::px ( 20.0f ) };

	draw::fill_round ( *studio::stage_now.target, chip, studio::px ( studio::radius_control ), active ? studio::ink ( studio::tone::ACCENT ) : draw::color { 0.0f, 0.0f, 0.0f, 0.55f } );
	studio::label ( chip, title, draw::type_role::SMALL, active ? studio::ink ( studio::tone::ACCENT_INK ) : draw::from_hex ( 0xE6E8EB ), studio::align::CENTER );
}

void workbench::viewer_side_frame ( comp::composition& open, int32_t index ) {
	viewer_state& now = viewer_now;
	comp::look_kind kept = comp::look_now.view;
	double moment = static_cast < double > ( preview_index ( open, open.time ) ) / open.rate;

	comp::look_now.view = now.views [ index ];

	uint64_t stamp = preview_key ( );
	bool stale = now.side_shown [ index ] != open.id || now.side_stamps [ index ] != stamp || now.side_times [ index ] != moment;

	if ( stale && ( !preview_now.moving || now.sides [ index ].width == 0 ) ) {
		comp::compose_frame ( open, moment, now.sides [ index ] );
		now.side_shown [ index ] = open.id;
		now.side_stamps [ index ] = stamp;
		now.side_times [ index ] = moment;
	}

	comp::look_now.view = kept;
}

void workbench::viewer_side_pane ( draw::rect pane, comp::composition& open, int32_t index ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect place = viewer_fit ( pane, static_cast < float > ( open.width ), static_cast < float > ( open.height ), studio::px ( 12.0f ) );
	uint64_t id = studio::stage_id ( index, studio::stage_id ( "viewer_pane" ) );

	viewer_side_frame ( open, index );
	draw::fill ( target, place, draw::from_hex ( 0x000000 ) );

	if ( viewer_now.sides [ index ].width > 0 )
		draw::canvas_show ( viewer_now.sides [ index ], target, place );

	draw::outline_round ( target, draw::inset ( place, -1.0f ), 0.0f, 1.0f, studio::ink ( studio::tone::LINE ) );
	viewer_pane_title ( pane, viewer_now.views [ index ], false );

	if ( studio::stage_pressed ( id, pane ) )
		viewer_now.pane = index;
}

draw::rect workbench::viewer_panes ( draw::rect stage, comp::composition& open ) {
	viewer_state& now = viewer_now;
	int32_t layout = now.layout == 2 || now.layout == 4 ? now.layout : 1;

	now.pane = base::clamp ( now.pane, 0, layout - 1 );

	if ( layout == 1 )
		return stage;

	draw::surface& target = *studio::stage_now.target;

	draw::fill ( target, stage, studio::ink ( studio::tone::LINE ) );

	for ( int32_t i = 0; i < layout; i++ ) {
		draw::rect pane = viewer_pane_rect ( stage, layout, i );

		draw::fill ( target, pane, studio::ink ( studio::tone::SUNKEN ) );

		if ( i != now.pane )
			viewer_side_pane ( pane, open, i );
	}

	return viewer_pane_rect ( stage, layout, now.pane );
}

void workbench::viewer_orbit ( draw::rect stage ) {
	viewer_state& now = viewer_now;
	comp::look_kind view = now.views [ now.pane ];
	uint64_t id = studio::stage_id ( "viewer_orbit" );

	if ( view < comp::look_kind::CUSTOM_1 || now.zoom > 0.0f || now.dragging_guide >= 0 )
		return;

	int32_t custom = static_cast < int32_t > ( view ) - static_cast < int32_t > ( comp::look_kind::CUSTOM_1 );

	if ( studio::stage_over ( stage ) && studio::stage_now.mouse.wheel != 0.0f )
		comp::look_now.distance [ custom ] = base::clamp ( comp::look_now.distance [ custom ] * ( studio::stage_now.mouse.wheel > 0.0f ? 0.9f : 1.0f / 0.9f ), 0.2f, 20.0f );

	if ( !studio::stage_drag ( id, stage ) )
		return;

	if ( !studio::stage_now.mouse.pressed ) {
		comp::look_now.orbit_across [ custom ] -= ( studio::stage_now.mouse.x - now.pan_from_x ) * viewer_orbit_speed;
		comp::look_now.orbit_down [ custom ] = base::clamp ( comp::look_now.orbit_down [ custom ] + ( studio::stage_now.mouse.y - now.pan_from_y ) * viewer_orbit_speed, -89.0f, 89.0f );
	}

	now.pan_from_x = studio::stage_now.mouse.x;
	now.pan_from_y = studio::stage_now.mouse.y;
}