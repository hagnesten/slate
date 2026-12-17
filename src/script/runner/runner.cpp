#include "script/runner/runner.h"
#include "script/ssc_parser/ssc_parser.h"
#include "script/py_parser/py_parser.h"
#include "script/py_builtins/py_builtins.h"
#include "script/builtins/builtins.h"
#include "script/js_parser/js_parser.h"
#include "script/js_builtins/js_builtins.h"
#include "script/js_prelude/js_prelude.h"
#include "script/js_ae/js_ae.h"
#include "script/js_scriptui/js_scriptui.h"
#include "script/py_library/py_library.h"
#include "script/jit/jit_run/jit_run.h"
#include "script/jit/jit_memory/jit_memory.h"
#include "script/compiler/compiler.h"
#include "script/vm/vm.h"
#include "comp/project/project.h"
#include "host/files/files.h"
#include "base/strings/strings.h"

script::run_keeper script::run_keep = nullptr;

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

bool script::run_source ( language which, const char* source, const char* file, int64_t steps, run_report& report, const base::json* given ) {
	tree parsed;
	program code;
	base::writer problem;
	base::writer folder;

	report.ok = false;
	report.parsed = false;
	folder_of ( file, folder );

	if ( source [ 0 ] == '\xEF' && source [ 1 ] == '\xBB' && source [ 2 ] == '\xBF' )
		source += 3;

	parsed.file = base::text ( file );
	code.dialect = which == language::PYTHON ? style::PYTHON : which == language::JAVASCRIPT ? style::JAVASCRIPT : style::SSC;

	bool read = false;

	if ( which == language::PYTHON )
		read = py_parse ( source, parsed, problem );
	else if ( which == language::JAVASCRIPT )
		read = js_parse ( source, parsed, problem );
	else
		read = ssc_parse ( source, parsed, problem );

	if ( !read ) {
		report.error.add ( file ).add ( ":" ).add ( problem.get ( ) );

		return false;
	}

	tree prelude;
	base::writer library;
	bool loaded = which == language::JAVASCRIPT;

	if ( which == language::JAVASCRIPT ) {
		base::writer broken;
		base::writer whole;

		whole.add ( js_prelude_source ).add ( js_ae_source ).add ( js_scriptui_source );
		prelude.file = base::text ( "(ae)" );

		if ( !js_parse ( whole.get ( ), prelude, broken ) ) {
			report.error.add ( "(ae):" ).add ( broken.get ( ) );

			return false;
		}
	}

	if ( which == language::PYTHON && py_library_build ( parsed, library ) ) {
		base::writer broken;

		prelude.file = base::text ( "(lib)" );
		loaded = true;

		if ( !py_parse ( library.get ( ), prelude, broken ) ) {
			report.error.add ( "(lib):" ).add ( broken.get ( ) );

			return false;
		}
	}

	if ( !compile_program ( parsed, code, file, folder.size ( ) ? folder.get ( ) : "", report.error, loaded ? &prelude : nullptr ) )
		return false;

	report.parsed = true;

	heap memory;
	machine m;
	object* globals = heap_new ( memory, kind::MAP );

	if ( given )
		map_put ( memory, *globals, "args", value_from_json ( memory, *given ) );

	m.output = &report.output;
	m.step_limit = steps > 0 ? steps : default_steps;
	m.jit = jit_now.on && jit_available ( );
	m.collect_inside = true;

	if ( comp::history_now.holding == 0 )
		comp::history_mark ( "Run script" );

	comp::history_now.holding++;

	bool ran = vm_start ( m, code, memory, globals );

	m.collect_inside = false;

	if ( ran && code.dialect == style::JAVASCRIPT && !m.waiting ) {
		value last = m.last;
		value drained;
		int32_t at = map_find ( *globals, make_text ( memory, "__drain" ) );

		if ( at >= 0 )
			ran = py_call_value ( m, globals->items [ at ], nullptr, 0, drained );

		if ( ran && drained.type == kind::MAP && map_find_text ( *drained.ref, "__unhandled" ) >= 0 )
			ran = js_unhandled ( m, drained.ref->items [ map_find_text ( *drained.ref, "__unhandled" ) ] );

		m.last = last;
	}

	comp::history_now.holding--;
	report.steps = m.steps;

	if ( ran && run_keep && code.dialect == style::JAVASCRIPT && run_keep ( parsed, prelude, code, memory, m, report, file ) ) {
		report.kept = true;
		report.ok = true;

		return true;
	}

	if ( ran ) {
		if ( code.dialect == style::JAVASCRIPT ) {
			if ( m.last.type != kind::NONE && m.last.type != kind::UNDEFINED )
				js_inspect ( m, m.last, report.last, 0 );
		} else if ( m.last.type != kind::NONE ) {
			write_value_in ( m.last, report.last, true, code.dialect );
		}
	} else {
		report.error.add ( m.error.size ( ) ? m.error.get ( ) : "the script failed" );
	}

	jit_release ( m );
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