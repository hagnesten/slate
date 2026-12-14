#include "actions/project_actions/project_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "plugins/plugin_host/plugin_host.h"
#include "comp/project/project.h"

bool actions::project_new ( const base::json& args, base::json& result, base::writer& error ) {
	comp::project_reset ( );
	base::json_put ( result, "compositions", 0.0 );

	return true;
}

bool actions::project_save ( const base::json& args, base::json& result, base::writer& error ) {
	const char* path = base::json_text ( args, "path", comp::project_now.path.get ( ) );

	if ( !path [ 0 ] ) {
		error.add ( "the project has no file yet; pass a path" );

		return false;
	}

	if ( !comp::project_save ( path ) ) {
		error.add ( "could not write " ).add ( path );

		return false;
	}

	base::json_put ( result, "path", path );

	return true;
}

bool actions::project_open ( const base::json& args, base::json& result, base::writer& error ) {
	const char* path = base::json_text ( args, "path", "" );

	plugins::plugin_scan_beside ( path );

	if ( !comp::project_load ( path ) ) {
		error.add ( "could not open " ).add ( path ).add ( " as a Slate project" );

		return false;
	}

	return project_info ( args, result, error );
}

bool actions::project_info ( const base::json& args, base::json& result, base::writer& error ) {
	base::json_put ( result, "path", comp::project_now.path.get ( ) );
	base::json_put ( result, "unsaved_changes", static_cast < double > ( comp::project_now.changes ) );
	base::json_put ( result, "undo_steps", static_cast < double > ( comp::history_now.past.count ( ) ) );

	base::json& comps = base::json_set ( result, "compositions" );

	comps.kind = base::json_kind::ARRAY;

	for ( const comp::composition& each : comp::project_now.comps )
		describe_comp ( each, base::json_add ( comps ) );

	return true;
}

bool actions::edit_undo ( const base::json& args, base::json& result, base::writer& error ) {
	if ( comp::history_now.past.empty ( ) ) {
		error.add ( "nothing to undo" );

		return false;
	}

	base::json_put ( result, "undone", comp::history_now.labels.back ( ).get ( ) );

	return comp::history_undo ( );
}

bool actions::edit_redo ( const base::json& args, base::json& result, base::writer& error ) {
	if ( comp::history_now.future.empty ( ) ) {
		error.add ( "nothing to redo" );

		return false;
	}

	base::json_put ( result, "redone", comp::history_now.future_labels.back ( ).get ( ) );

	return comp::history_redo ( );
}

bool actions::edit_history ( const base::json& args, base::json& result, base::writer& error ) {
	base::json_put ( result, "redo_steps", static_cast < double > ( comp::history_now.future.count ( ) ) );

	base::json& steps = base::json_set ( result, "steps" );

	steps.kind = base::json_kind::ARRAY;

	for ( const base::text& label : comp::history_now.labels ) {
		base::json& step = base::json_add ( steps );

		step.kind = base::json_kind::STRING;
		step.string = label;
	}

	return true;
}

bool actions::action_list ( const base::json& args, base::json& result, base::writer& error ) {
	base::json& list = base::json_set ( result, "actions" );

	list.kind = base::json_kind::ARRAY;

	for ( const action& each : registry_now ) {
		base::json& made = base::json_add ( list );

		base::json_put ( made, "name", each.name );
		base::json_put ( made, "title", each.title );
		base::json_put ( made, "menu", each.menu );
		base::json_put ( made, "about", each.about );
	}

	return true;
}

void actions::project_actions_add ( ) {
	registry_add ( "project_new", "New project", "File", "Closes the current project without saving and starts an empty one.", project_new, false );
	with_keys ( with_text ( registry_add ( "project_save", "Save project", "File", "Writes the project to a .slate file. Without a path it saves to the file it was opened from.", project_save, false ), "path", false, "File to write, for example C:/work/intro.slate" ), "Ctrl+S" );
	with_keys ( with_text ( registry_add ( "project_open", "Open project", "File", "Opens a .slate project file, replacing the current project.", project_open, false ), "path", true, "File to open" ), "Ctrl+O" );
	registry_add ( "project_info", "Project summary", "File", "Lists every composition with its size, rate, duration and layer count.", project_info, false );
	with_keys ( registry_add ( "edit_undo", "Undo", "Edit", "Takes back the last change.", edit_undo, false ), "Ctrl+Z" );
	with_keys ( registry_add ( "edit_redo", "Redo", "Edit", "Reapplies the change that was last undone.", edit_redo, false ), "Ctrl+Shift+Z" );
	registry_add ( "edit_history", "Undo history", "Edit", "Lists the changes that can be undone, oldest first.", edit_history, false );
	registry_add ( "action_list", "List actions", "Help", "Lists every action with its title, menu and description.", action_list, false );
}