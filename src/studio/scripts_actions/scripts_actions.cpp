#include "studio/scripts_actions/scripts_actions.h"
#include "workbench/views/scripts/scripts.h"
#include "actions/registry/registry.h"
#include "host/files/files.h"
#include "base/strings/strings.h"

bool studio::scripts_language_arg ( const base::json& args, int32_t& out, base::writer& error ) {
	const char* wanted = base::json_text ( args, "language", "" );
	script::language which = script::language::SSC;

	if ( !wanted [ 0 ] )
		return true;

	if ( !script::language_find ( wanted, which ) ) {
		error.add ( "language must be ssc, python or javascript" );

		return false;
	}

	out = static_cast < int32_t > ( which );

	return true;
}

void studio::scripts_report ( base::json& result ) {
	int32_t which = workbench::scripts_now.language;
	workbench::scripts_state& now = workbench::scripts_now;

	base::json_put ( result, "language", which == 0 ? "ssc" : which == 1 ? "python" : "javascript" );
	base::json_put ( result, "path", now.paths [ which ].empty ( ) ? "" : now.paths [ which ].get ( ) );
	base::json_put ( result, "lines", static_cast < double > ( studio::code_line_count ( now.texts [ which ] ) ) );
	base::json_put ( result, "ran", now.ran );

	if ( now.ran ) {
		base::json_put ( result, "failed", now.failed );
		base::json_put ( result, "output", now.output.size ( ) ? now.output.get ( ) : "" );
		base::json_put ( result, "steps", static_cast < double > ( now.steps ) );
		base::json_put ( result, "error_line", static_cast < double > ( now.texts [ which ].marked ) );
	}
}

bool studio::scripts_set ( const base::json& args, base::json& result, base::writer& error ) {
	const char* path = base::json_text ( args, "path", "" );
	const char* text = base::json_text ( args, "text", "" );
	int32_t which = workbench::scripts_now.language;
	base::list < uint8_t > bytes;

	workbench::scripts_start ( );

	if ( path [ 0 ] ) {
		script::language found = script::language::SSC;

		if ( !script::language_of_file ( path, found ) ) {
			error.add ( "scripts end in .ssc, .py, .js or .jsx" );

			return false;
		}

		if ( !host::read_file ( path, bytes ) ) {
			error.add ( "cannot read " ).add ( path );

			return false;
		}

		bytes.push ( 0 );
		which = static_cast < int32_t > ( found );
	}

	if ( !scripts_language_arg ( args, which, error ) )
		return false;

	workbench::scripts_now.language = which;

	if ( path [ 0 ] ) {
		studio::code_set ( workbench::scripts_now.texts [ which ], reinterpret_cast < const char* > ( bytes.data ( ) ) );
		workbench::scripts_now.paths [ which ] = base::text ( path );
	} else if ( base::json_find ( args, "text" ) ) {
		studio::code_set ( workbench::scripts_now.texts [ which ], text );
	}

	workbench::scripts_now.texts [ which ].language = which;
	scripts_report ( result );

	return true;
}

bool studio::scripts_run_action ( const base::json& args, base::json& result, base::writer& error ) {
	int32_t which = workbench::scripts_now.language;

	workbench::scripts_start ( );

	if ( !scripts_language_arg ( args, which, error ) )
		return false;

	workbench::scripts_now.language = which;
	workbench::scripts_run ( );
	scripts_report ( result );

	return true;
}

bool studio::scripts_open_action ( const base::json& args, base::json& result, base::writer& error ) {
	if ( base::json_text ( args, "path", "" ) [ 0 ] )
		return scripts_set ( args, result, error );

	if ( !workbench::scripts_open ( ) ) {
		error.add ( "no script was opened" );

		return false;
	}

	scripts_report ( result );

	return true;
}

bool studio::scripts_save_action ( const base::json& args, base::json& result, base::writer& error ) {
	const char* path = base::json_text ( args, "path", "" );
	int32_t which = workbench::scripts_now.language;
	script::language found = script::language::SSC;

	workbench::scripts_start ( );

	if ( path [ 0 ] ) {
		if ( !script::language_of_file ( path, found ) || static_cast < int32_t > ( found ) != which ) {
			error.add ( "the file name must end the way the panel's language does: .ssc, .py or .js" );

			return false;
		}

		workbench::scripts_now.paths [ which ] = base::text ( path );
	}

	if ( workbench::scripts_now.paths [ which ].empty ( ) ) {
		error.add ( "give a path to save the script to" );

		return false;
	}

	if ( !workbench::scripts_save ( ) ) {
		error.add ( "cannot write " ).add ( workbench::scripts_now.paths [ which ].get ( ) );

		return false;
	}

	scripts_report ( result );

	return true;
}

void studio::scripts_actions_add ( ) {
	actions::action& set = actions::registry_add ( "scripts_set", "Put a script in the panel", "Script", "Shows a script in the Scripts panel's editor: typed text, or a file whose ending picks the language. Leaves the project alone.", scripts_set, false );

	actions::with_text ( set, "language", false, "ssc, python or javascript; the panel's language when left out" );
	actions::with_text ( set, "text", false, "The script itself" );
	actions::with_text ( set, "path", false, "A .ssc, .py, .js or .jsx file to open instead of text" );
	actions::with_keys ( actions::with_text ( actions::registry_add ( "scripts_run", "Run the panel's script", "Script", "Runs the script in the Scripts panel's editor, the same as its Run button, as one undo step, and reports what it printed and the line of any error.", scripts_run_action, false ), "language", false, "ssc, python or javascript; the panel's language when left out" ), "Ctrl+Enter" );
	actions::with_text ( actions::registry_add ( "scripts_open", "Open a script", "Script", "Opens a script file in the Scripts panel, from a path or a file dialog.", scripts_open_action, false ), "path", false, "The file to open; a file dialog when left out" );
	actions::with_text ( actions::registry_add ( "scripts_save", "Save the panel's script", "Script", "Saves the script in the Scripts panel's editor to its file, or to a new path.", scripts_save_action, false ), "path", false, "Where to save; the file it was opened from when left out" );
}