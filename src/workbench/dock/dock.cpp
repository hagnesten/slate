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
#include "studio/widgets/pane/pane.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "base/math/math.h"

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
	else
		studio::pane_hint ( studio::pane ( area, studio::view_title ( kind ), nullptr, studio::view_icon ( kind ) ), studio::view_title ( kind ), "Opens with a composition" );

	target.clip = kept;
}

void workbench::dock_draw ( studio::workspace active, draw::rect area ) {
	const studio::workspace_plan& plan = studio::workspace_plans [ static_cast < int32_t > ( active ) ];
	uint64_t id = studio::stage_id ( "dock" );
	float most_side = base::floor ( area.w * 0.3f );
	float left_goal = base::least ( studio::px ( plan.left_width ), most_side );
	float right_goal = base::least ( studio::px ( plan.right_width ), most_side );
	float bottom_goal = base::round ( area.h * plan.bottom_share / 4.0f ) * 4.0f;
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
	dock_view ( plan.left, west );
	dock_view ( plan.right, east );
	dock_view ( plan.bottom, low );
	studio::divider_down ( west.x + west.w - 1.0f, west.y, west.h );
	studio::divider_down ( east.x, east.y, east.h );

	if ( low.h > 0.0f )
		studio::divider_across ( low.x, low.y, low.w );
}