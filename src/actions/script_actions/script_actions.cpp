#include "actions/script_actions/script_actions.h"
#include "actions/script/script.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "host/files/files.h"
#include "base/strings/strings.h"

bool actions::run_script ( const base::json& args, base::json& result, base::writer& error ) {
	const char* text = base::json_text ( args, "script", "" );
	const char* path = base::json_text ( args, "path", "" );
	const char* language = base::json_text ( args, "language", "commands" );
	bool keep_going = base::json_flag ( args, "keep_going", false );
	base::list < uint8_t > file;
	base::list < char > read;

	if ( !base::equal ( language, "commands" ) ) {
		error.add ( "language must be commands" );

		return false;
	}

	if ( text [ 0 ] && path [ 0 ] ) {
		error.add ( "give either script or path, not both" );

		return false;
	}

	if ( path [ 0 ] ) {
		if ( !host::read_file ( path, file ) ) {
			error.add ( "could not read '" ).add ( path ).add ( "'" );

			return false;
		}

		for ( uint8_t each : file )
			read.push ( static_cast < char > ( each ) );

		read.push ( 0 );
		text = read.data ( );
	}

	if ( !text [ 0 ] ) {
		error.add ( "give the script text or a path to a script file" );

		return false;
	}

	base::writer out;
	int32_t stopped = 0;

	comp::history_mark ( "Run script" );
	comp::history_now.holding++;

	int32_t failed = script_run_with ( text, out, !keep_going, stopped );

	comp::history_now.holding--;
	base::json_put ( result, "failed", static_cast < double > ( failed ) );
	base::json_put ( result, "output", out.get ( ) );

	if ( stopped > 0 )
		base::json_put ( result, "stopped_at", static_cast < double > ( stopped ) );

	return true;
}

void actions::script_actions_add ( ) {
	action& run = registry_add ( "run_script", "Run script", "File", "Runs a script of Slate commands, one per line, as one undo step. It stops at the first line that fails unless keep_going is set, and always stops when a line that picks the composition or project fails, so later lines never edit the wrong one.", run_script, false );

	with_text ( run, "script", false, "The script text, one command per line" );
	with_text ( run, "path", false, "A script file to run instead of script text" );
	with_text ( run, "language", false, "commands (Slate's command lines); the default" );
	with_flag ( run, "keep_going", false, "true runs the remaining lines after a failure, except one that picks the composition or project" );
}