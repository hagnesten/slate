#include "script/debugger/debugger.h"
#include "script/ssc_parser/ssc_parser.h"
#include "script/py_parser/py_parser.h"
#include "script/py_builtins/py_builtins.h"
#include "script/py_library/py_library.h"
#include "script/js_parser/js_parser.h"
#include "script/js_builtins/js_builtins.h"
#include "script/js_prelude/js_prelude.h"
#include "script/js_ae/js_ae.h"
#include "script/js_scriptui/js_scriptui.h"
#include "script/compiler/compiler.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"

script::debug_session script::debug_now;

const char* const script::debug_mode_names [ 4 ] = { "continue", "over", "into", "out" };

bool script::debug_mode_find ( const char* name, debug_mode& out ) {
	for ( int32_t i = 0; i < 4; i++ ) {
		if ( base::equal_loose ( name, debug_mode_names [ i ] ) ) {
			out = static_cast < debug_mode > ( i );

			return true;
		}
	}

	return false;
}

void script::debug_stop ( ) {
	debug_session& d = debug_now;

	if ( d.holding && comp::history_now.holding > 0 )
		comp::history_now.holding--;

	d.holding = false;
	d.m = machine ( );
	heap_clear ( d.memory );
	heap_clear ( d.code.constants );
	d.code.protos.clear ( );
	d.code.files.clear ( );
	d.parsed = tree ( );
	d.prelude = tree ( );
	d.output.clear ( );
	d.error.clear ( );
	d.last.clear ( );
	d.names.clear ( );
	d.roots.clear ( );
	d.active = false;
	d.paused = false;
	d.finished = false;
	d.ok = false;
	d.drained = false;
	d.line = 0;
	d.depth = 0;
	d.steps = 0;
}

bool script::debug_parse ( language which, const char* source, tree& into, base::writer& error ) {
	if ( source [ 0 ] == '\xEF' && source [ 1 ] == '\xBB' && source [ 2 ] == '\xBF' )
		source += 3;

	if ( which == language::PYTHON )
		return py_parse ( source, into, error );

	if ( which == language::JAVASCRIPT )
		return js_parse ( source, into, error );

	return ssc_parse ( source, into, error );
}

bool script::debug_start ( language which, const char* source, const char* file, const base::list < int32_t >& breaks, debug_mode first, base::writer& error ) {
	debug_stop ( );

	debug_session& d = debug_now;
	base::writer problem;
	base::writer folder;
	bool loaded = false;

	d.which = which;
	d.file = base::text ( file );
	d.breaks = breaks;
	d.parsed.file = base::text ( file );
	d.code.dialect = which == language::PYTHON ? style::PYTHON : which == language::JAVASCRIPT ? style::JAVASCRIPT : style::SSC;
	folder_of ( file, folder );

	if ( !debug_parse ( which, source, d.parsed, problem ) ) {
		error.add ( file ).add ( ":" ).add ( problem.get ( ) );

		return false;
	}

	if ( which == language::JAVASCRIPT ) {
		base::writer whole;

		whole.add ( js_prelude_source ).add ( js_ae_source ).add ( js_scriptui_source );
		d.prelude.file = base::text ( "(ae)" );
		loaded = js_parse ( whole.get ( ), d.prelude, problem );
	} else if ( which == language::PYTHON ) {
		base::writer library;

		if ( py_library_build ( d.parsed, library ) ) {
			d.prelude.file = base::text ( "(lib)" );
			loaded = py_parse ( library.get ( ), d.prelude, problem );
		}
	}

	if ( !compile_program ( d.parsed, d.code, file, folder.size ( ) ? folder.get ( ) : "", error, loaded ? &d.prelude : nullptr ) )
		return false;

	for ( int32_t kid : d.parsed.nodes [ d.parsed.root ].kids ) {
		if ( kid < 0 )
			continue;

		const node& made = d.parsed.nodes [ kid ];
		int32_t assign = made.kind == node_kind::ASSIGN ? kid : made.kind == node_kind::EXPRESSION && !made.kids.empty ( ) && made.kids [ 0 ] >= 0 && d.parsed.nodes [ made.kids [ 0 ] ].kind == node_kind::ASSIGN ? made.kids [ 0 ] : -1;
		const char* name = ( made.kind == node_kind::LET || made.kind == node_kind::FUNCTION ) ? made.text.get ( ) : nullptr;

		if ( assign >= 0 && !d.parsed.nodes [ assign ].kids.empty ( ) && d.parsed.nodes [ assign ].kids [ 0 ] >= 0 && d.parsed.nodes [ d.parsed.nodes [ assign ].kids [ 0 ] ].kind == node_kind::NAME )
			name = d.parsed.nodes [ d.parsed.nodes [ assign ].kids [ 0 ] ].text.get ( );

		bool known = !name || !name [ 0 ];

		for ( const base::text& each : d.names )
			known = known || each.is ( name );

		if ( !known )
			d.names.push ( base::text ( name ) );
	}

	d.m.code = &d.code;
	d.m.memory = &d.memory;
	d.m.globals = heap_new ( d.memory, kind::MAP );
	d.m.dialect = d.code.dialect;
	d.m.natives = heap_new ( d.memory, kind::MAP );
	d.m.output = &d.output;
	d.m.step_limit = default_steps;
	d.m.jit = false;

	if ( d.m.dialect == style::JAVASCRIPT )
		js_globals ( d.m );

	value main;

	main.type = kind::FUNCTION;
	main.ref = heap_new ( d.memory, kind::FUNCTION );
	main.ref->proto = 0;
	d.m.stack.push ( main );

	if ( comp::history_now.holding == 0 )
		comp::history_mark ( "Debug script" );

	comp::history_now.holding++;
	d.holding = true;
	d.active = true;

	if ( !vm_call ( d.m, 0, false ) ) {
		debug_finish ( false );

		return true;
	}

	return debug_resume ( first == debug_mode::OVER ? debug_mode::INTO : first );
}

bool script::debug_place ( const machine& m, int32_t index, int32_t& line ) {
	line = 0;

	if ( index < 0 || index >= m.frames.count ( ) )
		return false;

	const frame& now = m.frames [ index ];
	const proto& code = m.code->protos [ now.proto ];
	int32_t pc = index == m.frames.count ( ) - 1 ? now.pc : now.at;

	if ( code.lines.empty ( ) )
		return false;

	if ( pc >= code.lines.count ( ) )
		pc = code.lines.count ( ) - 1;

	if ( pc < 0 )
		pc = 0;

	line = code.lines [ pc ];

	return code.file_marks [ pc ] == 0 && line > 0;
}

bool script::debug_breaks_at ( int32_t line ) {
	for ( int32_t each : debug_now.breaks )
		if ( each == line )
			return true;

	return false;
}

void script::debug_show ( const value& one, base::writer& out ) {
	base::writer made;

	if ( debug_now.m.dialect == style::JAVASCRIPT )
		js_inspect ( debug_now.m, one, made, 0 );
	else
		write_value_in ( one, made, true, debug_now.m.dialect );

	if ( made.size ( ) > 200 ) {
		out.add ( made.get ( ), 197 ).add ( "..." );

		return;
	}

	out.add ( made.size ( ) ? made.get ( ) : "" );
}

void script::debug_finish ( bool ran ) {
	debug_session& d = debug_now;

	d.finished = true;
	d.paused = false;
	d.ok = ran;
	d.steps = d.m.steps;

	if ( !ran )
		d.error.add ( d.m.error.size ( ) ? d.m.error.get ( ) : "the script failed" );

	if ( d.holding && comp::history_now.holding > 0 )
		comp::history_now.holding--;

	d.holding = false;
}

bool script::debug_resume ( debug_mode mode ) {
	debug_session& d = debug_now;
	machine& m = d.m;

	if ( !d.active || d.finished )
		return false;

	int32_t start_depth = d.depth;
	int32_t last_frames = m.frames.count ( );
	base::list < int32_t > marks;

	for ( int32_t i = 0; i <= last_frames; i++ ) {
		int32_t line = 0;

		if ( i > 0 && d.depth > 0 )
			debug_place ( m, i - 1, line );

		marks.push ( line );
	}

	if ( d.depth > 0 && d.depth < marks.count ( ) )
		marks [ d.depth ] = d.line;

	d.paused = false;

	for ( ;; ) {
		if ( m.frames.empty ( ) ) {
			if ( !d.drained ) {
				d.drained = true;

				if ( m.last.type != kind::NONE && m.last.type != kind::UNDEFINED )
					debug_show ( m.last, d.last );

				value drain = m.dialect == style::JAVASCRIPT ? map_get ( *m.globals, "__drain" ) : value ( );

				if ( drain.type == kind::FUNCTION ) {
					m.stack.push ( drain );

					if ( vm_call ( m, 0, false ) )
						continue;

					debug_finish ( false );

					return true;
				}
			} else if ( !m.stack.empty ( ) && m.stack.back ( ).type == kind::MAP && map_find_text ( *m.stack.back ( ).ref, "__unhandled" ) >= 0 ) {
				value reason = m.stack.back ( ).ref->items [ map_find_text ( *m.stack.back ( ).ref, "__unhandled" ) ];

				js_unhandled ( m, reason );
				debug_finish ( false );

				return true;
			}

			debug_finish ( true );

			return true;
		}

		int32_t line = 0;
		int32_t frames = m.frames.count ( );
		bool own = debug_place ( m, frames - 1, line );

		while ( marks.count ( ) <= frames )
			marks.push ( 0 );

		for ( int32_t i = last_frames + 1; i <= frames; i++ )
			marks [ i ] = 0;

		last_frames = frames;

		if ( own ) {
			bool moved = marks [ frames ] != line;
			bool returned = ( mode == debug_mode::OVER || mode == debug_mode::OUT ) && frames < start_depth;

			marks [ frames ] = line;

			bool stop = returned || ( moved && ( debug_breaks_at ( line ) || mode == debug_mode::INTO || ( mode == debug_mode::OVER && frames <= start_depth ) ) );

			if ( stop ) {
				d.paused = true;
				d.line = line;
				d.depth = frames;
				d.steps = m.steps;

				return true;
			}
		}

		if ( vm_step ( m ) )
			continue;

		if ( !m.failed )
			continue;

		if ( !m.handlers.empty ( ) && vm_recover ( m ) )
			continue;

		debug_finish ( false );

		return true;
	}
}

void script::debug_variables ( base::list < debug_variable >& out ) {
	debug_session& d = debug_now;
	machine& m = d.m;

	out.clear ( );

	if ( !d.active || !m.globals )
		return;

	if ( d.paused && !m.frames.empty ( ) ) {
		const frame& now = m.frames.back ( );
		const proto& code = m.code->protos [ now.proto ];
		base::list < base::text > seen;

		for ( int32_t i = code.spans.count ( ) - 1; i >= 0; i-- ) {
			const local_span& span = code.spans [ i ];
			char first = span.name.get ( ) ? span.name.get ( ) [ 0 ] : 0;
			bool named = ( first >= 'a' && first <= 'z' ) || ( first >= 'A' && first <= 'Z' ) || first == '_' || first == '$';
			bool fresh = true;

			if ( !named || span.name.is ( "this" ) || span.from > now.pc || ( span.to >= 0 && now.pc >= span.to ) )
				continue;

			for ( const base::text& each : seen )
				fresh = fresh && !each.is ( span.name.get ( ) );

			int32_t at = now.base + span.slot;

			if ( !fresh || at < 0 || at >= m.stack.count ( ) )
				continue;

			debug_variable& made = out.emplace ( );
			base::writer shown;

			seen.push ( span.name );
			made.name = span.name;

			if ( m.stack [ at ].type == kind::NONE && m.dialect == style::JAVASCRIPT )
				shown.add ( "(not set yet)" );
			else
				debug_show ( m.stack [ at ], shown );

			made.shown = base::text ( shown.size ( ) ? shown.get ( ) : "" );
		}

		for ( int32_t i = 0; now.closure && i < code.up_names.count ( ) && i < now.closure->ups.count ( ); i++ ) {
			const object* cell = now.closure->ups [ i ];
			value held = cell->open && cell->slot >= 0 && cell->slot < m.stack.count ( ) ? m.stack [ cell->slot ] : cell->held;
			debug_variable& made = out.emplace ( );
			base::writer shown;

			debug_show ( held, shown );
			made.name = code.up_names [ i ];
			made.shown = base::text ( shown.size ( ) ? shown.get ( ) : "" );
		}
	}

	for ( const base::text& each : d.names ) {
		int32_t at = map_find_text ( *m.globals, each.get ( ) );

		if ( at < 0 )
			continue;

		debug_variable& made = out.emplace ( );
		base::writer shown;

		debug_show ( m.globals->items [ at ], shown );
		made.name = each;
		made.shown = base::text ( shown.size ( ) ? shown.get ( ) : "" );
		made.global = true;
	}
}

void script::debug_calls ( base::list < debug_call >& out ) {
	const machine& m = debug_now.m;

	out.clear ( );

	for ( int32_t i = m.frames.count ( ) - 1; i >= 0; i-- ) {
		debug_call& made = out.emplace ( );
		int32_t line = 0;

		made.own = debug_place ( m, i, line );
		made.line = line;
		made.function = m.code->protos [ m.frames [ i ].proto ].name;
	}
}

bool script::debug_global_take ( object& globals, const char* name, value& kept, bool& had ) {
	int32_t at = map_find_text ( globals, name );

	had = at >= 0;

	if ( had )
		kept = globals.items [ at ];

	return had;
}

bool script::debug_eval ( const char* text, base::writer& out ) {
	debug_session& d = debug_now;
	machine& m = d.m;
	tree parsed;
	base::writer problem;

	if ( !d.active || !m.globals ) {
		out.add ( "start debugging first" );

		return false;
	}

	parsed.file = base::text ( "(console)" );

	if ( !debug_parse ( d.which, text, parsed, problem ) ) {
		out.add ( problem.size ( ) ? problem.get ( ) : "the console line could not be read" );

		return false;
	}

	if ( parsed.root < 0 || parsed.nodes [ parsed.root ].kids.empty ( ) )
		return true;

	base::list < int32_t > statements = parsed.nodes [ parsed.root ].kids;
	int32_t body = tree_add ( parsed, node_kind::BLOCK, 1, 1 );
	int32_t function = tree_add ( parsed, node_kind::FUNCTION, 1, 1 );
	int32_t made_proto = -1;

	parsed.nodes [ body ].kids = statements;
	parsed.nodes [ function ].text = base::text ( "(console)" );
	tree_kid ( parsed, function, body );

	if ( !compile_more ( parsed, function, d.code, problem, made_proto ) ) {
		out.add ( problem.size ( ) ? problem.get ( ) : "the console line could not be compiled" );

		return false;
	}

	value chunk;

	chunk.type = kind::FUNCTION;
	chunk.ref = heap_new ( d.memory, kind::FUNCTION );
	chunk.ref->proto = made_proto;
	d.roots.push ( chunk );
	d.evaluations++;

	base::list < base::text > names;
	base::list < int32_t > slots;
	base::list < object* > cells;
	base::list < value > kept;
	base::list < bool > had;

	if ( d.paused && !m.frames.empty ( ) ) {
		const frame& now = m.frames.back ( );
		const proto& code = m.code->protos [ now.proto ];

		for ( int32_t i = code.spans.count ( ) - 1; i >= 0; i-- ) {
			const local_span& span = code.spans [ i ];
			bool fresh = !span.name.is ( "this" ) && span.from <= now.pc && ( span.to < 0 || now.pc < span.to ) && now.base + span.slot < m.stack.count ( );

			for ( const base::text& each : names )
				fresh = fresh && !each.is ( span.name.get ( ) );

			if ( !fresh )
				continue;

			names.push ( span.name );
			slots.push ( now.base + span.slot );
			cells.push ( nullptr );
		}

		for ( int32_t i = 0; now.closure && i < code.up_names.count ( ) && i < now.closure->ups.count ( ); i++ ) {
			names.push ( code.up_names [ i ] );
			slots.push ( -1 );
			cells.push ( now.closure->ups [ i ] );
		}
	}

	for ( int32_t i = 0; i < names.count ( ); i++ ) {
		value old;
		bool present = false;
		object* cell = cells [ i ];
		value current = cell ? ( cell->open && cell->slot >= 0 && cell->slot < m.stack.count ( ) ? m.stack [ cell->slot ] : cell->held ) : m.stack [ slots [ i ] ];

		debug_global_take ( *m.globals, names [ i ].get ( ), old, present );
		kept.push ( old );
		had.push ( present );
		map_put ( *m.memory, *m.globals, names [ i ].get ( ), current );
	}

	int32_t stack = m.stack.count ( );
	int32_t frames = m.frames.count ( );
	int32_t handlers = m.handlers.count ( );
	value last = m.last;

	m.last = make_undefined ( );
	m.stack.push ( chunk );

	bool ran = vm_call ( m, 0, false ) && ( m.frames.count ( ) <= frames || vm_run ( m ) );

	if ( ran ) {
		if ( m.last.type != kind::NONE && m.last.type != kind::UNDEFINED )
			debug_show ( m.last, out );
	} else {
		int32_t cut = base::find ( m.error.size ( ) ? m.error.get ( ) : "", "\n" );

		out.add ( m.error.size ( ) ? m.error.get ( ) : "the console line failed", cut >= 0 ? cut : m.error.size ( ) );

		while ( m.frames.count ( ) > frames ) {
			vm_close ( m, m.frames.back ( ).base );
			m.frames.pop ( );
		}

		m.handlers.resize ( handlers );
		m.failed = false;
		m.fatal = false;
		m.error.clear ( );
	}

	m.stack.resize ( stack );
	m.last = last;

	for ( int32_t i = 0; i < names.count ( ); i++ ) {
		int32_t at = map_find_text ( *m.globals, names [ i ].get ( ) );
		value now = at >= 0 ? m.globals->items [ at ] : make_undefined ( );
		object* cell = cells [ i ];

		if ( cell && cell->open && cell->slot >= 0 && cell->slot < m.stack.count ( ) )
			m.stack [ cell->slot ] = now;
		else if ( cell )
			cell->held = now;
		else
			m.stack [ slots [ i ] ] = now;

		if ( had [ i ] ) {
			m.globals->items [ at ] = kept [ i ];
		} else if ( at >= 0 ) {
			m.globals->keys.remove_at ( at );
			m.globals->items.remove_at ( at );
		}
	}

	return ran;
}

void script::debug_break ( int32_t line, bool on ) {
	debug_session& d = debug_now;

	for ( int32_t i = 0; i < d.breaks.count ( ); i++ ) {
		if ( d.breaks [ i ] == line ) {
			if ( !on )
				d.breaks.remove_at ( i );

			return;
		}
	}

	if ( on )
		d.breaks.push ( line );
}