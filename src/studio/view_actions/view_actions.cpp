#include "studio/view_actions/view_actions.h"
#include "studio/frame/frame.h"
#include "studio/finder/finder.h"
#include "studio/theme/theme.h"
#include "studio/motion/motion.h"
#include "actions/registry/registry.h"
#include "actions/comp_actions/comp_actions.h"
#include "workbench/playback/playback.h"
#include "workbench/views/inspector/inspector.h"
#include "comp/project/project.h"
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

bool studio::play_toggle ( const base::json& args, base::json& result, base::writer& error ) {
	if ( !comp::project_comp ( comp::project_now.active ) ) {
		error.add ( "no composition is open" );

		return false;
	}

	workbench::playback_set ( !workbench::playback_now.playing );
	base::json_put ( result, "playing", workbench::playback_now.playing );

	return true;
}

bool studio::play_stop ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::playback_set ( false );
	base::json_put ( result, "playing", false );

	return true;
}

bool studio::play_back ( const base::json& args, base::json& result, base::writer& error ) {
	base::json step;

	base::json_put ( step, "frames", -1.0 );

	return actions::comp_step ( step, result, error );
}

bool studio::play_start ( const base::json& args, base::json& result, base::writer& error ) {
	base::json step;

	base::json_put ( step, "to", "start" );

	return actions::comp_step ( step, result, error );
}

bool studio::play_end ( const base::json& args, base::json& result, base::writer& error ) {
	base::json step;

	base::json_put ( step, "to", "end" );

	return actions::comp_step ( step, result, error );
}

bool studio::view_help ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::inspector_now.helping = base::json_flag ( args, "open", !workbench::inspector_now.helping );
	base::json_put ( result, "open", workbench::inspector_now.helping );

	return true;
}

bool studio::view_state ( const base::json& args, base::json& result, base::writer& error ) {
	const char* const levels [ 3 ] = { "full", "reduced", "off" };

	base::json_put ( result, "workspace", workspace_names [ static_cast < int32_t > ( frame_now.active ) ] );
	base::json_put ( result, "theme", theme_now.dark ? "dark" : "light" );
	base::json_put ( result, "motion", levels [ static_cast < int32_t > ( motion_shared.level ) ] );
	base::json_put ( result, "finder_open", finder_now.open );
	base::json_put ( result, "playing", workbench::playback_now.playing );
	base::json_put ( result, "help_open", workbench::inspector_now.helping );

	return true;
}

void studio::view_actions_add ( ) {
	actions::with_keys ( actions::with_text ( actions::registry_add ( "view_theme", "Switch theme", "View", "Switches between the dark and light theme, or sets the one named.", view_theme, false ), "theme", false, "dark or light; switches when left out" ), "Ctrl+T" );
	actions::with_text ( actions::registry_add ( "view_motion", "Interface motion", "View", "Sets how much the interface animates: full, reduced or off. Steps to the next level when none is named.", view_motion, false ), "level", false, "full, reduced or off" );
	actions::with_keys ( actions::registry_add ( "view_finder", "Find anything", "View", "Opens the finder, which lists every action and runs typed commands.", view_finder, false ), "Ctrl+F" );
	actions::with_keys ( actions::registry_add ( "play_toggle", "Play or pause", "Composition", "Starts playback of the open composition from the playhead, or pauses it.", play_toggle, false ), "Space" );
	actions::registry_add ( "play_stop", "Stop playback", "Composition", "Stops playback and leaves the playhead where it is.", play_stop, false );
	actions::with_keys ( actions::registry_add ( "play_back", "Step back", "Composition", "Moves the playhead one frame back.", play_back, false ), "Ctrl+Left" );
	actions::with_keys ( actions::registry_add ( "play_start", "Go to start", "Composition", "Moves the playhead to the first frame.", play_start, false ), "Home" );
	actions::with_keys ( actions::registry_add ( "play_end", "Go to end", "Composition", "Moves the playhead to the last frame.", play_end, false ), "End" );
	actions::with_keys ( actions::with_flag ( actions::registry_add ( "view_help", "What can I do here?", "Help", "Shows or hides the list of things you can do with what is selected.", view_help, false ), "open", false, "true shows it, false hides it; switches when left out" ), "F1" );
	actions::registry_add ( "view_state", "Interface state", "View", "Reports the workspace, theme, motion level and whether the finder is open.", view_state, false );
	actions::with_text ( actions::registry_add ( "view_workspace", "Go to workspace", "Window", "Shows one of the workspaces: edit, motion, color, audio, text, track or deliver.", view_workspace, false ), "name", true, "Workspace name" );
}