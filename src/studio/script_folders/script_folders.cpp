#include "studio/script_folders/script_folders.h"
#include "workbench/views/scripts/scripts.h"
#include "plugins/plugin_menus/plugin_menus.h"
#include "templates/custom/custom.h"
#include "actions/registry/registry.h"
#include "script/runner/runner.h"
#include "host/files/files.h"
#include "host/file_pick/file_pick.h"
#include "host/window/window.h"
#include "base/strings/strings.h"

studio::script_folders_state studio::script_folders_now;

void studio::script_folders_default ( base::writer& out ) {
	base::writer where;

	templates::custom_default_folder ( where );

	if ( where.size ( ) && where.get ( ) [ 0 ] )
		out.add ( where.get ( ) ).add ( "/Scripts" );
}

bool studio::script_folders_before ( const char* a, const char* b ) {
	for ( int32_t i = 0; ; i++ ) {
		char x = base::lower ( a [ i ] );
		char y = base::lower ( b [ i ] );

		if ( x != y || !x )
			return x < y;
	}
}

bool studio::script_folders_list ( const char* folder, base::list < base::text >& names ) {
	base::list < host::folder_entry > entries;
	script::language found = script::language::SSC;

	names.clear ( );

	if ( !folder || !folder [ 0 ] || !host::list_folder ( folder, entries ) )
		return false;

	for ( const host::folder_entry& each : entries ) {
		if ( each.folder || !script::language_of_file ( each.name.get ( ), found ) )
			continue;

		int32_t at = names.count ( );

		names.push ( each.name );

		while ( at > 0 && script_folders_before ( names [ at ].get ( ), names [ at - 1 ].get ( ) ) ) {
			base::text held = names [ at - 1 ];

			names [ at - 1 ] = names [ at ];
			names [ at ] = held;
			at--;
		}
	}

	return true;
}

void studio::script_folders_open ( const char* root ) {
	script_folders_state& now = script_folders_now;
	base::writer where;
	base::writer startup;

	if ( root && root [ 0 ] )
		where.add ( root );
	else
		script_folders_default ( where );

	now.root = base::text ( where.size ( ) ? where.get ( ) : "" );
	now.open = !now.root.empty ( );
	now.menu.clear ( );
	now.startup.clear ( );
	now.panels.clear ( );
	plugins::menu_forget_script ( -2 );

	if ( !now.open )
		return;

	base::writer docked;

	startup.add ( now.root.get ( ) ).add ( "/Startup" );
	docked.add ( now.root.get ( ) ).add ( "/ScriptUI Panels" );
	script_folders_list ( now.root.get ( ), now.menu );
	script_folders_list ( startup.get ( ), now.startup );
	script_folders_list ( docked.get ( ), now.panels );

	for ( int32_t i = 0; i < now.panels.count ( ); i++ ) {
		base::writer name;
		base::writer problem;
		base::json arguments;

		name.add ( "scriptui_panel_item_" ).number ( i + 1 );
		base::json_put ( arguments, "name", now.panels [ i ].get ( ) );
		plugins::menu_add ( -2, name.get ( ), "Window", "Script panels", now.panels [ i ].get ( ), "scriptui_panel", arguments, problem );
	}

	for ( int32_t i = 0; i < now.menu.count ( ); i++ ) {
		base::writer name;
		base::writer problem;
		base::json arguments;

		name.add ( "scripts_folder_item_" ).number ( i + 1 );
		base::json_put ( arguments, "name", now.menu [ i ].get ( ) );
		plugins::menu_add ( -2, name.get ( ), "File", "Scripts", now.menu [ i ].get ( ), "scripts_menu_run", arguments, problem );
	}
}

bool studio::script_folders_run ( const char* path, base::writer& log ) {
	script::run_report report;
	bool ran = script::run_file ( path, 0, report );

	log.add ( log.size ( ) ? "\n" : "" ).add ( "== " ).add ( path ).add ( "\n" );

	if ( report.output.size ( ) )
		log.add ( report.output.get ( ) );

	if ( !ran )
		log.add ( log.size ( ) && log.get ( ) [ log.size ( ) - 1 ] != '\n' ? "\n" : "" ).add ( report.error.size ( ) ? report.error.get ( ) : "the script failed" );

	return ran;
}

int32_t studio::script_folders_startup ( ) {
	script_folders_state& now = script_folders_now;

	now.ran = 0;
	now.failed = 0;
	now.log.clear ( );

	for ( const base::text& each : now.startup ) {
		base::writer path;

		path.add ( now.root.get ( ) ).add ( "/Startup/" ).add ( each.get ( ) );

		if ( script_folders_run ( path.get ( ), now.log ) )
			now.ran++;
		else
			now.failed++;
	}

	if ( now.startup.count ( ) > 0 ) {
		workbench::scripts_start ( );
		workbench::scripts_now.output.clear ( );
		workbench::scripts_now.output.add ( now.log.size ( ) ? now.log.get ( ) : "" );
		workbench::scripts_now.ran = true;
		workbench::scripts_now.failed = now.failed > 0;
	}

	return now.ran;
}

void studio::script_folders_report ( base::json& result ) {
	script_folders_state& now = script_folders_now;
	base::json& menu = base::json_set ( result, "scripts" );
	base::json& startup = base::json_set ( result, "startup" );
	base::json& panels = base::json_set ( result, "panels" );

	menu.kind = base::json_kind::ARRAY;
	startup.kind = base::json_kind::ARRAY;
	panels.kind = base::json_kind::ARRAY;
	base::json_put ( result, "folder", now.root.get ( ) ? now.root.get ( ) : "" );

	for ( const base::text& each : now.menu ) {
		base::json& one = base::json_add ( menu );

		one.kind = base::json_kind::STRING;
		one.string = each;
	}

	for ( const base::text& each : now.startup ) {
		base::json& one = base::json_add ( startup );

		one.kind = base::json_kind::STRING;
		one.string = each;
	}

	for ( const base::text& each : now.panels ) {
		base::json& one = base::json_add ( panels );

		one.kind = base::json_kind::STRING;
		one.string = each;
	}
}

bool studio::scripts_startup_action ( const base::json& args, base::json& result, base::writer& error ) {
	const char* folder = base::json_text ( args, "folder", "" );

	if ( folder [ 0 ] || !script_folders_now.open )
		script_folders_open ( folder );

	if ( !script_folders_now.open ) {
		error.add ( "Slate has no user folder to keep scripts in" );

		return false;
	}

	script_folders_startup ( );
	script_folders_report ( result );
	base::json_put ( result, "ran", static_cast < double > ( script_folders_now.ran ) );
	base::json_put ( result, "failed", static_cast < double > ( script_folders_now.failed ) );
	base::json_put ( result, "output", script_folders_now.log.size ( ) ? script_folders_now.log.get ( ) : "" );

	return true;
}

bool studio::scripts_folder_action ( const base::json& args, base::json& result, base::writer& error ) {
	script_folders_open ( base::json_text ( args, "folder", "" ) );

	if ( !script_folders_now.open ) {
		error.add ( "Slate has no user folder to keep scripts in" );

		return false;
	}

	script_folders_report ( result );

	return true;
}

bool studio::scripts_menu_run_action ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "name", "" );
	base::writer path;
	base::writer log;
	bool known = false;

	for ( const base::text& each : script_folders_now.menu )
		known = known || each.is ( name );

	if ( !known ) {
		error.add ( "the Scripts folder has no script '" ).add ( name ).add ( "'" );

		return false;
	}

	path.add ( script_folders_now.root.get ( ) ).add ( "/" ).add ( name );

	bool ran = script_folders_run ( path.get ( ), log );

	workbench::scripts_start ( );
	workbench::scripts_now.output.clear ( );
	workbench::scripts_now.output.add ( log.size ( ) ? log.get ( ) : "" );
	workbench::scripts_now.ran = true;
	workbench::scripts_now.failed = !ran;
	base::json_put ( result, "ran", ran );
	base::json_put ( result, "output", log.size ( ) ? log.get ( ) : "" );

	return true;
}

bool studio::scripts_run_file_action ( const base::json& args, base::json& result, base::writer& error ) {
	const char* given = base::json_text ( args, "path", "" );
	base::list < base::text > chosen;
	base::writer log;
	script::language found = script::language::SSC;

	if ( !given [ 0 ] ) {
		if ( !host::pick_available ( ) || !host::pick_files ( host::window_now.handle, chosen ) || chosen.empty ( ) ) {
			error.add ( "no script was chosen" );

			return false;
		}

		given = chosen [ 0 ].get ( );
	}

	if ( !script::language_of_file ( given, found ) ) {
		error.add ( given ).add ( ": scripts end in .ssc, .py, .js or .jsx" );

		return false;
	}

	bool ran = script_folders_run ( given, log );

	workbench::scripts_start ( );
	workbench::scripts_now.output.clear ( );
	workbench::scripts_now.output.add ( log.size ( ) ? log.get ( ) : "" );
	workbench::scripts_now.ran = true;
	workbench::scripts_now.failed = !ran;
	base::json_put ( result, "ran", ran );
	base::json_put ( result, "output", log.size ( ) ? log.get ( ) : "" );

	return true;
}

void studio::script_folders_actions_add ( ) {
	actions::action& file = actions::registry_add ( "scripts_run_file", "Run script file", "File", "Runs a Slate Script, Python or JavaScript file, from a path or a file dialog, as one undo step, and shows what it printed in the Scripts panel.", scripts_run_file_action, true );

	file.group = "Scripts";
	actions::with_text ( file, "path", false, "The script to run; a file dialog when left out" );

	actions::action& startup = actions::registry_add ( "scripts_startup", "Run startup scripts", "File", "Runs every script in the Startup folder inside the Scripts folder, in name order, the way Slate does when it starts, and shows their output in the Scripts panel.", scripts_startup_action, true );

	startup.group = "Scripts";
	actions::with_text ( startup, "folder", false, "A Scripts folder to use instead of the one in Slate's user folder" );

	actions::action& folder = actions::registry_add ( "scripts_folder", "Scripts folder", "File", "Lists the scripts in the Scripts folder, which appear under File > Scripts, and the ones in its Startup folder, which run when Slate starts.", scripts_folder_action, false );

	folder.group = "Scripts";
	actions::with_text ( folder, "folder", false, "A Scripts folder to use instead of the one in Slate's user folder" );
	actions::with_text ( actions::registry_add ( "scripts_menu_run", "Run from the Scripts menu", "", "Runs a script from the Scripts folder by its file name, the same as picking it under File > Scripts.", scripts_menu_run_action, true ), "name", true, "The script's file name, such as titles.jsx" );
}