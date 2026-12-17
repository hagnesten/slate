#include "studio/scripts_actions/scripts_actions.h"
#include "workbench/views/scripts/scripts.h"
#include "actions/registry/registry.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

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

void studio::scripts_debug_report ( base::json& result ) {
	script::debug_session& d = script::debug_now;
	base::list < script::debug_variable > variables;
	base::list < script::debug_call > calls;

	scripts_report ( result );
	base::json_put ( result, "debugging", d.active && !d.finished );
	base::json_put ( result, "paused", d.paused );
	base::json_put ( result, "finished", d.finished );
	base::json_put ( result, "line", static_cast < double > ( d.paused ? d.line : 0 ) );
	script::debug_variables ( variables );
	script::debug_calls ( calls );

	base::json& names = base::json_set ( result, "variables" );
	base::json& stack = base::json_set ( result, "calls" );
	base::json& lines = base::json_set ( result, "breakpoints" );

	names.kind = base::json_kind::OBJECT;
	stack.kind = base::json_kind::ARRAY;
	lines.kind = base::json_kind::ARRAY;

	for ( const script::debug_variable& each : variables )
		base::json_put ( names, each.name.get ( ), each.shown.get ( ) );

	for ( const script::debug_call& each : calls ) {
		base::json& one = base::json_add ( stack );

		base::json_put ( one, "function", each.function.get ( ) );
		base::json_put ( one, "line", static_cast < double > ( each.line ) );
		base::json_put ( one, "own", each.own );
	}

	for ( int32_t each : workbench::scripts_now.texts [ workbench::scripts_now.language ].breaks ) {
		base::json& one = base::json_add ( lines );

		one.kind = base::json_kind::NUMBER;
		one.number = static_cast < double > ( each );
	}
}

bool studio::scripts_debug_action ( const base::json& args, base::json& result, base::writer& error ) {
	const char* given = base::json_text ( args, "breakpoints", "" );
	const char* first = base::json_text ( args, "mode", "" );
	script::debug_mode mode = script::debug_mode::CONTINUE;

	if ( base::json_find ( args, "text" ) || base::json_text ( args, "path", "" ) [ 0 ] || base::json_text ( args, "language", "" ) [ 0 ] ) {
		base::json shown;

		if ( !scripts_set ( args, shown, error ) )
			return false;
	}

	workbench::scripts_start ( );

	studio::code_text& text = workbench::scripts_now.texts [ workbench::scripts_now.language ];

	if ( base::json_find ( args, "breakpoints" ) ) {
		text.breaks.clear ( );

		for ( int32_t at = 0; given [ at ]; ) {
			int64_t line = 0;
			int32_t end = at;
			base::writer digits;

			while ( given [ end ] && given [ end ] != ',' && given [ end ] != ' ' )
				end++;

			digits.add ( given + at, end - at );

			if ( digits.size ( ) && base::parse_whole ( digits.get ( ), line ) && line > 0 )
				text.breaks.push ( static_cast < int32_t > ( line ) );

			at = given [ end ] ? end + 1 : end;
		}
	}

	if ( first [ 0 ] && !script::debug_mode_find ( first, mode ) ) {
		error.add ( "mode must be continue, over, into or out" );

		return false;
	}

	if ( !first [ 0 ] )
		mode = text.breaks.empty ( ) ? script::debug_mode::INTO : script::debug_mode::CONTINUE;

	script::debug_stop ( );
	workbench::scripts_debug ( mode );
	scripts_debug_report ( result );

	return true;
}

bool studio::scripts_step_action ( const base::json& args, base::json& result, base::writer& error ) {
	script::debug_mode mode = script::debug_mode::OVER;
	const char* given = base::json_text ( args, "mode", "over" );

	if ( !script::debug_mode_find ( given, mode ) ) {
		error.add ( "mode must be continue, over, into or out" );

		return false;
	}

	if ( !script::debug_now.active || script::debug_now.finished || !script::debug_now.paused ) {
		error.add ( "no script is paused; start one with scripts_debug" );

		return false;
	}

	workbench::scripts_debug ( mode );
	scripts_debug_report ( result );

	return true;
}

bool studio::scripts_break_action ( const base::json& args, base::json& result, base::writer& error ) {
	int32_t line = static_cast < int32_t > ( base::json_number ( args, "line", 0.0 ) );

	workbench::scripts_start ( );

	studio::code_text& text = workbench::scripts_now.texts [ workbench::scripts_now.language ];
	bool on = base::json_flag ( args, "on", !code_breaks_at ( text, line ) );

	if ( line < 1 || line > code_line_count ( text ) ) {
		error.add ( "the script has lines 1 to " ).number ( code_line_count ( text ) );

		return false;
	}

	if ( code_breaks_at ( text, line ) != on )
		code_break_toggle ( text, line );

	text.toggled = 0;

	if ( script::debug_now.active )
		script::debug_break ( line, on );

	scripts_debug_report ( result );

	return true;
}

bool studio::scripts_console_action ( const base::json& args, base::json& result, base::writer& error ) {
	const char* text = base::json_text ( args, "text", "" );
	base::writer shown;

	if ( !script::debug_now.active ) {
		error.add ( "the console works while a script is being debugged; start one with scripts_debug" );

		return false;
	}

	int32_t before = script::debug_now.output.size ( );

	workbench::scripts_console_run ( text );

	const char* all = script::debug_now.output.size ( ) ? script::debug_now.output.get ( ) : "";

	shown.add ( all + base::least ( before, script::debug_now.output.size ( ) ) );
	base::json_put ( result, "console", shown.size ( ) ? shown.get ( ) : "" );
	scripts_debug_report ( result );

	return true;
}

bool studio::scripts_debug_stop_action ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::scripts_debug_stop ( );
	scripts_debug_report ( result );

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

	actions::action& debug = actions::registry_add ( "scripts_debug", "Debug script", "File", "Runs the Scripts panel's script under the debugger: it stops at breakpoints, or on its first line when there are none, and reports the line, the variables in scope and the calls that led there.", scripts_debug_action, false );

	debug.group = "Scripts";
	actions::with_text ( debug, "breakpoints", false, "Lines to stop at, such as 3,7; the panel's red dots when left out" );
	actions::with_text ( debug, "mode", false, "continue runs to a breakpoint, into stops on the first line" );
	actions::with_text ( debug, "language", false, "ssc, python or javascript; the panel's language when left out" );
	actions::with_text ( debug, "text", false, "A script to put in the panel first" );
	actions::with_text ( debug, "path", false, "A script file to open first" );
	actions::with_keys ( debug, "Ctrl+F5" );

	actions::action& step = actions::registry_add ( "scripts_step", "Step the paused script", "File", "Moves a paused script on: over the current line, into the function it calls, out of the current function, or on to the next breakpoint.", scripts_step_action, false );

	step.group = "Scripts";
	actions::with_text ( step, "mode", false, "over, into, out or continue; over when left out" );
	actions::with_keys ( step, "Ctrl+F10" );

	actions::action& mark = actions::registry_add ( "scripts_break", "Toggle breakpoint", "File", "Puts a breakpoint on a line of the panel's script, or takes it away; works before and during debugging.", scripts_break_action, false );

	mark.group = "Scripts";
	actions::with_number ( mark, "line", true, "Line number, from 1" );
	actions::with_flag ( mark, "on", false, "true sets it, false clears it; switches when left out" );

	actions::action& console = actions::registry_add ( "scripts_console", "Evaluate in the paused script", "File", "Runs a line in the paused script's scope, reading and changing its variables, and prints the result in the panel's output.", scripts_console_action, false );

	console.group = "Scripts";
	actions::with_text ( console, "text", true, "What to evaluate, such as total * 2" );

	actions::action& stop = actions::registry_add ( "scripts_debug_stop", "Stop debugging", "File", "Stops the script being debugged and keeps what it printed.", scripts_debug_stop_action, false );

	stop.group = "Scripts";
	actions::with_keys ( stop, "Ctrl+Shift+F5" );
}