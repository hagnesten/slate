#include "studio/view_actions/view_actions.h"
#include "studio/frame/frame.h"
#include "studio/finder/finder.h"
#include "studio/theme/theme.h"
#include "studio/motion/motion.h"
#include "actions/registry/registry.h"
#include "base/strings/strings.h"

bool studio::view_theme ( const base::json& args, base::json& result, base::writer& error ) {
	const char* wanted = base::json_text ( args, "theme", "" );

	if ( wanted [ 0 ] && !base::equal_loose ( wanted, "dark" ) && !base::equal_loose ( wanted, "light" ) ) {
		error.add ( "theme must be dark or light" );

		return false;
	}

	theme_fade ( wanted [ 0 ] ? base::equal_loose ( wanted, "dark" ) : !theme_now.dark );
	base::json_put ( result, "theme", theme_now.dark ? "dark" : "light" );

	return true;
}

bool studio::view_motion ( const base::json& args, base::json& result, base::writer& error ) {
	const char* const names [ 3 ] = { "full", "reduced", "off" };
	const char* wanted = base::json_text ( args, "level", "" );
	int32_t found = -1;

	for ( int32_t i = 0; i < 3; i++ )
		if ( base::equal_loose ( wanted, names [ i ] ) )
			found = i;

	if ( !wanted [ 0 ] )
		found = ( static_cast < int32_t > ( motion_shared.level ) + 1 ) % 3;

	if ( found < 0 ) {
		error.add ( "level must be full, reduced or off" );

		return false;
	}

	motion_shared.level = static_cast < motion_level > ( found );
	base::json_put ( result, "level", names [ found ] );

	return true;
}

bool studio::view_workspace ( const base::json& args, base::json& result, base::writer& error ) {
	const char* wanted = base::json_text ( args, "name", "" );

	for ( int32_t i = 0; i < workspace_count; i++ ) {
		if ( !base::equal_loose ( wanted, workspace_names [ i ] ) )
			continue;

		frame_now.active = static_cast < workspace > ( i );
		base::json_put ( result, "workspace", workspace_names [ i ] );

		return true;
	}

	error.add ( "name must be one of edit, motion, color, audio, text, track, deliver" );

	return false;
}

bool studio::view_finder ( const base::json& args, base::json& result, base::writer& error ) {
	finder_open ( );
	base::json_put ( result, "open", true );

	return true;
}

bool studio::view_state ( const base::json& args, base::json& result, base::writer& error ) {
	const char* const levels [ 3 ] = { "full", "reduced", "off" };

	base::json_put ( result, "workspace", workspace_names [ static_cast < int32_t > ( frame_now.active ) ] );
	base::json_put ( result, "theme", theme_now.dark ? "dark" : "light" );
	base::json_put ( result, "motion", levels [ static_cast < int32_t > ( motion_shared.level ) ] );
	base::json_put ( result, "finder_open", finder_now.open );

	return true;
}

void studio::view_actions_add ( ) {
	actions::with_keys ( actions::with_text ( actions::registry_add ( "view_theme", "Switch theme", "View", "Switches between the dark and light theme, or sets the one named.", view_theme, false ), "theme", false, "dark or light; switches when left out" ), "Ctrl+T" );
	actions::with_text ( actions::registry_add ( "view_motion", "Interface motion", "View", "Sets how much the interface animates: full, reduced or off. Steps to the next level when none is named.", view_motion, false ), "level", false, "full, reduced or off" );
	actions::with_keys ( actions::registry_add ( "view_finder", "Find anything", "View", "Opens the finder, which lists every action and runs typed commands.", view_finder, false ), "Ctrl+F" );
	actions::registry_add ( "view_state", "Interface state", "View", "Reports the workspace, theme, motion level and whether the finder is open.", view_state, false );
	actions::with_text ( actions::registry_add ( "view_workspace", "Go to workspace", "Window", "Shows one of the workspaces: edit, motion, color, audio, text, track or deliver.", view_workspace, false ), "name", true, "Workspace name" );
}