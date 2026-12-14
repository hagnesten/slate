#include "actions/script_actions/script_actions.h"
#include "actions/script/script.h"
#include "script/runner/runner.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "host/files/files.h"
#include "base/strings/strings.h"

bool actions::run_script ( const base::json& args, base::json& result, base::writer& error ) {
	const char* text = base::json_text ( args, "script", "" );
	const char* path = base::json_text ( args, "path", "" );
	const char* language = base::json_text ( args, "language", "" );
	bool keep_going = base::json_flag ( args, "keep_going", false );
	base::list < uint8_t > file;
	base::list < char > read;
	script::language which = script::language::SSC;
	bool coded = false;

	if ( language [ 0 ] && !base::equal ( language, "commands" ) ) {
		if ( !script::language_find ( language, which ) ) {
			error.add ( "language must be commands, ssc, python or js" );

			return false;
		}

		coded = true;
	} else if ( !language [ 0 ] && path [ 0 ] ) {
		coded = script::language_of_file ( path, which );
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

	if ( coded ) {
		script::run_report report;
		double steps = base::json_number ( args, "steps", static_cast < double > ( script::default_steps ) );

		if ( steps < 1000.0 || steps > 1.0e12 ) {
			error.add ( "steps must be from 1000 to 1000000000000" );

			return false;
		}

		bool ran = script::run_source ( which, text, path [ 0 ] ? path : "(script)", static_cast < int64_t > ( steps ), report );

		base::json_put ( result, "output", report.output.size ( ) ? report.output.get ( ) : "" );
		base::json_put ( result, "last", report.last.size ( ) ? report.last.get ( ) : "" );
		base::json_put ( result, "steps", static_cast < double > ( report.steps ) );

		if ( !ran ) {
			if ( report.output.size ( ) )
				error.add ( report.output.get ( ) );

			error.add ( report.error.size ( ) ? report.error.get ( ) : "the script failed" );

			return false;
		}

		return true;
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

bool actions::file_read_text ( const base::json& args, base::json& result, base::writer& error ) {
	const char* path = base::json_text ( args, "path", "" );
	base::list < uint8_t > bytes;

	if ( !path [ 0 ] || !host::read_file ( path, bytes ) ) {
		error.add ( "cannot read " ).add ( path );

		return false;
	}

	if ( bytes.count ( ) > 16 * 1024 * 1024 ) {
		error.add ( "the file is larger than 16 MB" );

		return false;
	}

	int32_t lines = bytes.empty ( ) ? 0 : 1;
	base::writer text;

	for ( int32_t i = 0; i < bytes.count ( ); i++ ) {
		if ( bytes [ i ] == 0 ) {
			error.add ( "the file is not text" );

			return false;
		}

		if ( bytes [ i ] == '\r' )
			continue;

		if ( bytes [ i ] == '\n' && i + 1 < bytes.count ( ) )
			lines++;

		text.letter ( static_cast < char > ( bytes [ i ] ) );
	}

	base::json_put ( result, "text", text.size ( ) ? text.get ( ) : "" );
	base::json_put ( result, "lines", static_cast < double > ( lines ) );

	return true;
}

void actions::script_actions_add ( ) {
	with_text ( registry_add ( "file_read_text", "Read a text file", "File", "Returns the text of a file of up to 16 MB, with line endings made \\n, so scripts can read data such as CSV or JSON.", file_read_text, false ), "path", true, "The file to read" );

	action& run = registry_add ( "run_script", "Run script", "File", "Runs a script as one undo step: Slate's command lines, or a program in Slate Script. Command lines stop at the first line that fails unless keep_going is set, and always stop when a line that picks the composition or project fails. A program is checked completely before it starts, stops at the step limit, and reports errors with file, line and column; it returns what it printed and the value of its last statement.", run_script, false );

	with_text ( run, "script", false, "The script text" );
	with_text ( run, "path", false, "A script file to run instead of script text; its ending picks the language when language is left out" );
	with_text ( run, "language", false, "commands (Slate's command lines, the default), ssc (Slate Script), python or js" );
	with_flag ( run, "keep_going", false, "For command lines: run the remaining lines after a failure, except one that picks the composition or project" );
	with_number ( run, "steps", false, "For programs: how many steps may run before the script is stopped; 200000000 when left out" );
}