#include "workbench/dock/dock.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/views/timeline/timeline.h"
#include "workbench/views/bin/bin.h"
#include "workbench/views/inspector/inspector.h"
#include "workbench/views/queue_view/queue_view.h"
#include "workbench/views/shelf/shelf.h"
#include "workbench/views/scopes/scopes.h"
#include "workbench/views/mixer/mixer.h"
#include "workbench/views/character/character.h"
#include "workbench/views/tracker/tracker.h"
#include "workbench/views/curves/curves.h"
#include "workbench/views/node_view/node_view.h"
#include "workbench/views/scripts/scripts.h"
#include "workbench/views/plugin_view/plugin_view.h"
#include "workbench/views/plugin_panel_view/plugin_panel_view.h"
#include "workbench/views/info_view/info_view.h"
#include "workbench/views/align_view/align_view.h"
#include "workbench/views/marker_view/marker_view.h"
#include "workbench/views/effect_controls/effect_controls.h"
#include "workbench/views/paint_view/paint_view.h"
#include "workbench/views/shortcut_view/shortcut_view.h"
#include "workbench/views/script_panel_view/script_panel_view.h"
#include "studio/widgets/pane/pane.h"
#include "studio/stage/stage.h"
#include "studio/veil/veil.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "studio/widgets/label/label.h"
#include "base/math/math.h"
#include "base/writer/writer.h"

workbench::dock_state workbench::dock_now;

void workbench::dock_view ( studio::view_kind kind, draw::rect area ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;

	if ( area.w < 1.0f || area.h < 1.0f || kind == studio::view_kind::NONE )
		return;

	target.clip = draw::overlap ( kept, area );
	studio::stage_mark ( studio::stage_id ( static_cast < int64_t > ( kind ), studio::stage_id ( "spot_view" ) ), area );

	if ( kind == studio::view_kind::VIEWER )
		viewer_view ( area );
	else if ( kind == studio::view_kind::TIMELINE )
		timeline_view ( area );
	else if ( kind == studio::view_kind::BIN )
		bin_view ( area );
	else if ( kind == studio::view_kind::INSPECTOR )
		inspector_view ( area );
	else if ( kind == studio::view_kind::QUEUE )
		queue_view ( area );
	else if ( kind == studio::view_kind::EFFECTS )
		effects_view ( area );
	else if ( kind == studio::view_kind::TEMPLATES )
		templates_view ( area );
	else if ( kind == studio::view_kind::SCOPES )
		scopes_view ( area );
	else if ( kind == studio::view_kind::MIXER )
		mixer_view ( area );
	else if ( kind == studio::view_kind::CHARACTER )
		character_view ( area );
	else if ( kind == studio::view_kind::TRACKER )
		tracker_view ( area );
	else if ( kind == studio::view_kind::CURVES )
		curves_view ( area );
	else if ( kind == studio::view_kind::NODES )
		node_view ( area );
	else if ( kind == studio::view_kind::SCRIPTS )
		scripts_view ( area );
	else if ( kind == studio::view_kind::PLUGINS )
		plugin_view ( area );
	else if ( kind == studio::view_kind::PLUGIN_PANELS )
		plugin_panel_view ( area );
	else if ( kind == studio::view_kind::INFO )
		info_view ( area );
	else if ( kind == studio::view_kind::ALIGN )
		align_view ( area );
	else if ( kind == studio::view_kind::MARKERS )
		marker_view ( area );
	else if ( kind == studio::view_kind::EFFECT_CONTROLS )
		effect_controls_view ( area );
	else if ( kind == studio::view_kind::PAINT )
		paint_view ( area );
	else if ( kind == studio::view_kind::SHORTCUTS )
		shortcut_view ( area );
	else if ( kind == studio::view_kind::SCRIPT_PANELS )
		script_panel_view ( area );
	else
		studio::pane_hint ( studio::pane ( area, studio::view_title ( kind ), nullptr, studio::view_icon ( kind ) ), studio::view_title ( kind ), "Opens with a composition" );

	target.clip = kept;
}

float workbench::dock_units ( float pixels, float most ) {
	float kept = base::clamp ( pixels, studio::px ( dock_side_least ), base::most ( most, studio::px ( dock_side_least ) ) );

	return base::round ( kept / studio::scale_now / 4.0f ) * 4.0f;
}

void workbench::dock_grips ( studio::workspace_plan& plan, draw::rect whole, draw::rect west, draw::rect east, draw::rect low, float most_side ) {
	draw::surface& target = *studio::stage_now.target;
	uint64_t id = studio::stage_id ( "dock" );
	float reach = studio::px ( 3.0f );
	float mouse_x = studio::stage_now.mouse.x;
	float mouse_y = studio::stage_now.mouse.y;
	uint64_t grip_ids [ 3 ] = { studio::stage_id ( "left_grip", id ), studio::stage_id ( "right_grip", id ), studio::stage_id ( "bottom_grip", id ) };
	draw::rect grips [ 3 ] = {
		draw::rect { west.x + west.w - reach, west.y, reach * 2.0f, west.h },
		draw::rect { east.x - reach, east.y, reach * 2.0f, east.h },
		draw::rect { low.x, low.y - reach, low.w, reach * 2.0f }
	};
	bool shown [ 3 ] = { west.w > 0.0f, east.w > 0.0f, low.h > 0.0f };

	for ( int32_t i = 0; i < 3; i++ ) {
		if ( !shown [ i ] )
			continue;

		bool dragging = studio::stage_drag ( grip_ids [ i ], grips [ i ] );
		bool hot = dragging || ( studio::stage_now.held == 0 && studio::stage_over ( grips [ i ] ) );

		if ( dragging && i == 0 ) {
			plan.left_width = dock_units ( mouse_x - whole.x, most_side );
			studio::motion_snap ( studio::stage_motion ( studio::stage_id ( "left", id ), 0.0f ), base::least ( studio::px ( plan.left_width ), most_side ) );
		}

		if ( dragging && i == 1 ) {
			plan.right_width = dock_units ( whole.x + whole.w - mouse_x, most_side );
			studio::motion_snap ( studio::stage_motion ( studio::stage_id ( "right", id ), 0.0f ), base::least ( studio::px ( plan.right_width ), most_side ) );
		}

		if ( dragging && i == 2 ) {
			float share = base::clamp ( ( whole.y + whole.h - mouse_y ) / whole.h, dock_bottom_least, dock_bottom_most );

			plan.bottom_share = base::round ( share * 100.0f ) / 100.0f;
			studio::motion_snap ( studio::stage_motion ( studio::stage_id ( "bottom", id ), 0.0f ), base::round ( whole.h * plan.bottom_share / 4.0f ) * 4.0f );
		}

		float lit = studio::stage_fade ( studio::stage_id ( "lit", grip_ids [ i ] ), hot );

		if ( lit <= 0.0f )
			continue;

		if ( i == 2 )
			draw::fill ( target, draw::rect { low.x, low.y - 1.0f, low.w, 2.0f }, studio::ink ( studio::tone::ACCENT, lit ) );
		else
			draw::fill ( target, draw::rect { grips [ i ].x + reach - 1.0f, grips [ i ].y, 2.0f, grips [ i ].h }, studio::ink ( studio::tone::ACCENT, lit ) );
	}
}

void workbench::dock_aim_rest ( int32_t keep ) {
	uint64_t id = studio::stage_id ( "aim", studio::stage_id ( "dock_move" ) );

	for ( int32_t i = 0; i < studio::dock_slot_count; i++ )
		if ( i != keep )
			studio::motion_snap ( studio::stage_motion ( studio::stage_id ( static_cast < int64_t > ( i ), id ), 0.0f ), 0.0f );
}

void workbench::dock_moves ( studio::workspace active, const draw::rect* slots ) {
	draw::surface& target = *studio::stage_now.target;
	studio::workspace_plan& plan = studio::workspace_layouts [ static_cast < int32_t > ( active ) ];
	const studio::pointer& mouse = studio::stage_now.mouse;
	uint64_t id = studio::stage_id ( "dock_move" );
	int32_t holding = -1;

	for ( int32_t i = 0; i < studio::dock_slot_count; i++ ) {
		draw::rect head { slots [ i ].x, slots [ i ].y, slots [ i ].w, base::least ( studio::px ( studio::bar_panel ), slots [ i ].h ) };
		uint64_t grab = studio::stage_id ( static_cast < int64_t > ( i ), id );

		if ( studio::workspace_slot ( plan, static_cast < studio::dock_slot > ( i ) ) == studio::view_kind::NONE || head.w < 1.0f || head.h < 1.0f )
			continue;

		studio::stage_drag ( grab, head );

		if ( studio::stage_now.held == grab )
			holding = i;
	}

	if ( holding < 0 ) {
		dock_aim_rest ( -1 );
		dock_now = dock_state ( );

		return;
	}

	if ( dock_now.moving != holding ) {
		dock_now.moving = holding;
		dock_now.travelling = false;
		dock_now.from_x = mouse.x;
		dock_now.from_y = mouse.y;
	}

	if ( base::absolute ( mouse.x - dock_now.from_x ) + base::absolute ( mouse.y - dock_now.from_y ) > studio::px ( 6.0f ) )
		dock_now.travelling = true;

	dock_now.aiming = -1;

	for ( int32_t i = 0; i < studio::dock_slot_count && dock_now.travelling; i++ )
		if ( i != holding && slots [ i ].w > 0.0f && slots [ i ].h > 0.0f && draw::inside ( slots [ i ], mouse.x, mouse.y ) )
			dock_now.aiming = i;

	studio::view_kind carried = studio::workspace_slot ( plan, static_cast < studio::dock_slot > ( holding ) );

	dock_aim_rest ( dock_now.aiming );

	if ( dock_now.aiming >= 0 ) {
		draw::rect aim = slots [ dock_now.aiming ];
		base::writer words;

		float lit = studio::stage_arrive ( studio::stage_id ( static_cast < int64_t > ( dock_now.aiming ), studio::stage_id ( "aim", id ) ), studio::motion_quick );

		draw::fill ( target, aim, studio::ink ( studio::tone::PANEL, 0.88f * lit ) );
		draw::fill ( target, aim, studio::ink ( studio::tone::ACCENT, 0.12f * lit ) );
		draw::outline_round ( target, aim, studio::px ( studio::radius_control ), 2.0f, studio::ink ( studio::tone::ACCENT, lit ) );
		words.add ( "Put " ).add ( studio::view_title ( carried ) ).add ( " here" );
		studio::label ( studio::center_in ( aim, aim.w, studio::px ( studio::row_default ) ), words.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::INK, lit ), studio::align::CENTER );
	}

	if ( !mouse.released )
		return;

	if ( dock_now.travelling && dock_now.aiming >= 0 )
		studio::workspace_place ( active, static_cast < studio::dock_slot > ( dock_now.aiming ), carried );

	dock_now = dock_state ( );
}

void workbench::dock_draw ( studio::workspace active, draw::rect area ) {
	studio::workspace_plan& plan = studio::workspace_layouts [ static_cast < int32_t > ( active ) ];
	uint64_t id = studio::stage_id ( "dock" );
	draw::rect whole = area;
	float most_side = base::floor ( area.w * 0.3f );
	float left_goal = plan.left == studio::view_kind::NONE ? 0.0f : base::least ( studio::px ( plan.left_width ), most_side );
	float right_goal = plan.right == studio::view_kind::NONE ? 0.0f : base::least ( studio::px ( plan.right_width ), most_side );
	float bottom_goal = plan.bottom == studio::view_kind::NONE ? 0.0f : base::round ( area.h * plan.bottom_share / 4.0f ) * 4.0f;
	studio::motion_value& left = studio::stage_motion ( studio::stage_id ( "left", id ), left_goal );
	studio::motion_value& right = studio::stage_motion ( studio::stage_id ( "right", id ), right_goal );
	studio::motion_value& bottom = studio::stage_motion ( studio::stage_id ( "bottom", id ), bottom_goal );

	studio::motion_aim ( left, left_goal, dock_settle, studio::motion_ease::OUT );
	studio::motion_aim ( right, right_goal, dock_settle, studio::motion_ease::OUT );
	studio::motion_aim ( bottom, bottom_goal, dock_settle, studio::motion_ease::OUT );

	draw::rect low = studio::cut_bottom ( area, base::round ( studio::motion_read ( bottom ) ) );
	draw::rect west = studio::cut_left ( area, base::round ( studio::motion_read ( left ) ) );
	draw::rect east = studio::cut_right ( area, base::round ( studio::motion_read ( right ) ) );

	dock_view ( studio::view_kind::VIEWER, area );
	const studio::view_kind kinds [ studio::dock_slot_count ] = { plan.left, plan.right, plan.bottom };
	const draw::rect rooms [ studio::dock_slot_count ] = { west, east, low };

	for ( int32_t i = 0; i < studio::dock_slot_count; i++ ) {
		float seen = studio::veil_enter ( studio::stage_id ( static_cast < int64_t > ( i ), studio::stage_id ( "dock_enter" ) ), static_cast < uint64_t > ( kinds [ i ] ), rooms [ i ], dock_settle );

		dock_view ( kinds [ i ], rooms [ i ] );
		studio::veil_end ( seen );
	}
	if ( west.w > 0.0f )
		studio::divider_down ( west.x + west.w - 1.0f, west.y, west.h );

	if ( east.w > 0.0f )
		studio::divider_down ( east.x, east.y, east.h );

	if ( low.h > 0.0f )
		studio::divider_across ( low.x, low.y, low.w );

	draw::rect slots [ studio::dock_slot_count ] = { west, east, low };

	dock_grips ( plan, whole, west, east, low, most_side );
	dock_moves ( active, slots );
}