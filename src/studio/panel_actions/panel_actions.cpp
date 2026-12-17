#include "studio/panel_actions/panel_actions.h"
#include "studio/frame/frame.h"
#include "workbench/dock/dock.h"
#include "actions/registry/registry.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool studio::panel_workspace ( const base::json& args, workspace& out, base::writer& error ) {
	const char* wanted = base::json_text ( args, "workspace", "" );

	out = frame_now.active;

	if ( !wanted [ 0 ] )
		return true;

	for ( int32_t i = 0; i < workspace_count; i++ ) {
		if ( !base::equal_loose ( wanted, workspace_names [ i ] ) )
			continue;

		out = static_cast < workspace > ( i );

		return true;
	}

	error.add ( "workspace must be one of edit, motion, color, audio, text, track, deliver" );

	return false;
}

void studio::panel_report ( workspace which, base::json& result ) {
	workspace_plan& plan = workspace_layouts [ static_cast < int32_t > ( which ) ];

	base::json_put ( result, "workspace", workspace_names [ static_cast < int32_t > ( which ) ] );
	base::json_put ( result, "left", view_names [ static_cast < int32_t > ( plan.left ) ] );
	base::json_put ( result, "right", view_names [ static_cast < int32_t > ( plan.right ) ] );
	base::json_put ( result, "bottom", view_names [ static_cast < int32_t > ( plan.bottom ) ] );
	base::json_put ( result, "left_width", static_cast < double > ( plan.left_width ) );
	base::json_put ( result, "right_width", static_cast < double > ( plan.right_width ) );
	base::json_put ( result, "bottom_share", static_cast < double > ( plan.bottom_share ) );
}

bool studio::panel_place ( const base::json& args, base::json& result, base::writer& error ) {
	workspace which = workspace::EDIT;
	dock_slot slot = dock_slot::LEFT;
	view_kind kind = view_kind::NONE;

	if ( !panel_workspace ( args, which, error ) )
		return false;

	if ( !dock_slot_named ( base::json_text ( args, "slot", "" ), slot ) ) {
		error.add ( "slot must be left, right or bottom" );

		return false;
	}

	if ( !view_named ( base::json_text ( args, "panel", "" ), kind ) || kind == view_kind::VIEWER ) {
		error.add ( "panel must be one of bin, inspector, timeline, effects, scopes, mixer, templates, character, tracker, queue, curves, nodes, scripts, script_panels, plugins or none" );

		return false;
	}

	workspace_place ( which, slot, kind );
	panel_report ( which, result );

	return true;
}

bool studio::panel_size ( const base::json& args, base::json& result, base::writer& error ) {
	workspace which = workspace::EDIT;

	if ( !panel_workspace ( args, which, error ) )
		return false;

	workspace_plan& plan = workspace_layouts [ static_cast < int32_t > ( which ) ];
	double left = base::json_number ( args, "left", plan.left_width );
	double right = base::json_number ( args, "right", plan.right_width );
	double bottom = base::json_number ( args, "bottom", plan.bottom_share );

	if ( left < workbench::dock_side_least || right < workbench::dock_side_least || left > 1200.0 || right > 1200.0 ) {
		error.add ( "left and right must be between 160 and 1200 pixels" );

		return false;
	}

	if ( ( bottom < workbench::dock_bottom_least || bottom > workbench::dock_bottom_most ) && plan.bottom != view_kind::NONE ) {
		error.add ( "bottom must be a share of the height between 0.15 and 0.7" );

		return false;
	}

	plan.left_width = base::round ( static_cast < float > ( left ) / 4.0f ) * 4.0f;
	plan.right_width = base::round ( static_cast < float > ( right ) / 4.0f ) * 4.0f;
	plan.bottom_share = static_cast < float > ( bottom );
	panel_report ( which, result );

	return true;
}

bool studio::panel_reset ( const base::json& args, base::json& result, base::writer& error ) {
	workspace which = workspace::EDIT;

	if ( base::equal_loose ( base::json_text ( args, "workspace", "" ), "all" ) ) {
		for ( int32_t i = 0; i < workspace_count; i++ )
			workspace_reset ( static_cast < workspace > ( i ) );

		panel_report ( frame_now.active, result );

		return true;
	}

	if ( !panel_workspace ( args, which, error ) )
		return false;

	workspace_reset ( which );
	panel_report ( which, result );

	return true;
}

bool studio::panel_layout ( const base::json& args, base::json& result, base::writer& error ) {
	workspace which = workspace::EDIT;

	if ( !panel_workspace ( args, which, error ) )
		return false;

	panel_report ( which, result );

	return true;
}

void studio::panel_actions_add ( ) {
	actions::action& place = actions::registry_add ( "panel_place", "Move panel", "Window", "Puts a panel on the left, right or bottom of a workspace. A panel already shown elsewhere in that workspace trades places with the one it replaces. Dragging a panel by its title does the same.", panel_place, false );

	actions::with_text ( place, "slot", true, "left, right or bottom" );
	actions::with_text ( place, "panel", true, "bin, inspector, timeline, effects, scopes, mixer, templates, character, tracker, queue, curves, nodes, scripts, script_panels, plugins or none" );
	actions::with_text ( place, "workspace", false, "The workspace to change; the one shown when left out" );

	actions::action& size = actions::registry_add ( "panel_size", "Resize panels", "Window", "Sets the width of the left and right panels in pixels and the bottom panel's share of the height. Dragging the lines between panels does the same.", panel_size, false );

	actions::with_number ( size, "left", false, "Left panel width, 160 to 1200 pixels" );
	actions::with_number ( size, "right", false, "Right panel width, 160 to 1200 pixels" );
	actions::with_number ( size, "bottom", false, "Bottom panel share of the height, 0.15 to 0.7" );
	actions::with_text ( size, "workspace", false, "The workspace to change; the one shown when left out" );
	actions::with_text ( actions::registry_add ( "panel_reset", "Reset panels", "Window", "Puts a workspace's panels back where they started, or every workspace's with workspace=all.", panel_reset, false ), "workspace", false, "A workspace name or all; the one shown when left out" );
	actions::with_text ( actions::registry_add ( "panel_layout", "Panel layout", "Window", "Reports which panel sits on the left, right and bottom of a workspace and their sizes.", panel_layout, false ), "workspace", false, "A workspace name; the one shown when left out" );
}