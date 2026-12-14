#include "script/runner/runner.h"
#include "script/ssc_parser/ssc_parser.h"
#include "script/py_parser/py_parser.h"
#include "script/py_builtins/py_builtins.h"
#include "script/compiler/compiler.h"
#include "script/vm/vm.h"
#include "comp/project/project.h"
#include "host/files/files.h"
#include "base/strings/strings.h"

bool script::language_find ( const char* name, language& out ) {
	if ( base::equal_loose ( name, "ssc" ) || base::equal_loose ( name, "slate" ) || base::equal_loose ( name, "slate script" ) ) {
		out = language::SSC;

		return true;
	}

	if ( base::equal_loose ( name, "python" ) || base::equal_loose ( name, "py" ) ) {
		out = language::PYTHON;

		return true;
	}

	if ( base::equal_loose ( name, "js" ) || base::equal_loose ( name, "javascript" ) || base::equal_loose ( name, "jsx" ) ) {
		out = language::JAVASCRIPT;

		return true;
	}

	return false;
}

bool script::language_of_file ( const char* path, language& out ) {
	if ( base::ends_loose ( path, ".ssc" ) ) {
		out = language::SSC;

		return true;
	}

	if ( base::ends_loose ( path, ".py" ) ) {
		out = language::PYTHON;

		return true;
	}

	if ( base::ends_loose ( path, ".js" ) || base::ends_loose ( path, ".jsx" ) ) {
		out = language::JAVASCRIPT;

		return true;
	}

	return false;
}

void script::folder_of ( const char* path, base::writer& out ) {
	int32_t cut = -1;

	for ( int32_t i = 0; path [ i ]; i++ )
		if ( path [ i ] == '/' || path [ i ] == '\\' )
			cut = i;

	if ( cut > 0 )
		out.add ( path, cut );
}

bool script::run_source ( language which, const char* source, const char* file, int64_t steps, run_report& report ) {
	tree parsed;
	program code;
	base::writer problem;
	base::writer folder;

	report.ok = false;
	report.parsed = false;
	folder_of ( file, folder );

	if ( which == language::JAVASCRIPT ) {
		report.error.add ( file ).add ( ": JavaScript scripts do not run yet; use Slate Script (.ssc) or Python (.py)" );

		return false;
	}

	parsed.file = base::text ( file );
	code.dialect = which == language::PYTHON ? style::PYTHON : style::SSC;

	if ( !( which == language::PYTHON ? py_parse ( source, parsed, problem ) : ssc_parse ( source, parsed, problem ) ) ) {
		report.error.add ( file ).add ( ":" ).add ( problem.get ( ) );

		return false;
	}

	if ( !compile_program ( parsed, code, file, folder.size ( ) ? folder.get ( ) : "", report.error ) )
		return false;

	report.parsed = true;

	heap memory;
	machine m;
	object* globals = heap_new ( memory, kind::MAP );

	m.output = &report.output;
	m.step_limit = steps > 0 ? steps : default_steps;
	if ( comp::history_now.holding == 0 )
		comp::history_mark ( "Run script" );

	comp::history_now.holding++;

	bool ran = vm_start ( m, code, memory, globals );

	comp::history_now.holding--;
	report.steps = m.steps;

	if ( ran ) {
		if ( m.last.type != kind::NONE )
			write_value_in ( m.last, report.last, true, code.dialect );
	} else {
		report.error.add ( m.error.size ( ) ? m.error.get ( ) : "the script failed" );
	}

	heap_clear ( memory );
	heap_clear ( code.constants );
	report.ok = ran;

	return ran;
}

bool script::run_file ( const char* path, int64_t steps, run_report& report ) {
	base::list < uint8_t > bytes;
	language which = language::SSC;

	if ( !language_of_file ( path, which ) ) {
		report.error.add ( path ).add ( ": scripts end in .ssc, .py or .js" );

		return false;
	}

	if ( !host::read_file ( path, bytes ) ) {
		report.error.add ( path ).add ( ": cannot read the file" );

		return false;
	}

	bytes.push ( 0 );

	return run_source ( which, reinterpret_cast < const char* > ( bytes.data ( ) ), path, steps, report );
}