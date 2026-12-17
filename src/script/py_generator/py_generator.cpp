#include "script/py_generator/py_generator.h"
#include "script/js_builtins/js_builtins.h"
#include "script/js_units/js_units.h"
#include "script/py_builtins/py_builtins.h"
#include "script/py_class/py_class.h"

script::value script::py_generator_make ( machine& m, const value& callee, int32_t base, int32_t locals ) {
	value made;

	made.type = kind::GENERATOR;
	made.ref = heap_new ( *m.memory, kind::GENERATOR );
	made.ref->proto = callee.ref->proto;
	made.ref->held = callee;
	made.ref->text = m.code->protos [ callee.ref->proto ].name;
	made.ref->slot = 0;
	made.ref->role = py_generator_fresh;

	for ( int32_t i = base; i < base + locals; i++ )
		made.ref->items.push ( m.stack [ i ] );

	return made;
}

bool script::py_generator_next ( machine& m, const value& generator, value& out, bool& done ) {
	return py_generator_resume ( m, generator, m.dialect == style::JAVASCRIPT ? make_undefined ( ) : make_none ( ), out, done );
}

bool script::py_generator_resume ( machine& m, const value& generator, const value& sent, value& out, bool& done ) {
	if ( !py_generator_send ( m, generator, sent, out, done ) )
		return false;

	if ( done && m.dialect != style::JAVASCRIPT )
		out = make_none ( );

	return true;
}

bool script::py_delegate_start ( machine& m, value& from ) {
	if ( from.type == kind::GENERATOR )
		return true;

	value items = make_list ( *m.memory );

	if ( m.dialect == style::JAVASCRIPT ) {
		if ( !js_iterator_of ( m, from ) )
			return false;

		if ( from.type == kind::GENERATOR )
			return true;

		if ( from.type == kind::TEXT ) {
			js_code_points ( *m.memory, from, items.ref->items );
		} else if ( from.type == kind::LIST ) {
			items.ref->items = from.ref->items;
		} else {
			base::writer text;

			js_string ( m, from, text );
			text.add ( " is not iterable" );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}
	} else {
		if ( from.type == kind::INSTANCE ) {
			value got;
			bool found = false;

			if ( !py_dunder ( m, from, "__iter__", nullptr, 0, got, found ) )
				return false;

			if ( found && got.type == kind::INSTANCE ) {
				if ( !py_iter_check ( m, got ) )
					return false;

				from = got;

				return true;
			}

			if ( found )
				from = got;
		}

		if ( from.type == kind::GENERATOR )
			return true;

		if ( !py_iterate ( m, from, items.ref->items ) )
			return false;
	}

	value holder = make_list ( *m.memory );

	holder.ref->items.push ( items );
	holder.ref->items.push ( make_int ( 0 ) );
	from = holder;

	return true;
}

bool script::py_delegate_step ( machine& m, const value& holder, const value& sent, value& out, bool& done ) {
	done = false;

	if ( holder.type == kind::GENERATOR )
		return py_generator_send ( m, holder, sent, out, done );

	if ( holder.type == kind::INSTANCE ) {
		if ( !py_iter_step ( m, holder, out, done ) )
			return false;

		if ( done )
			out = make_none ( );

		return true;
	}

	const value& items = holder.ref->items [ 0 ];
	int64_t place = holder.ref->items [ 1 ].whole;

	if ( place >= items.ref->items.count ( ) ) {
		done = true;
		out = m.dialect == style::JAVASCRIPT ? make_undefined ( ) : make_none ( );

		return true;
	}

	out = items.ref->items [ static_cast < int32_t > ( place ) ];
	holder.ref->items [ 1 ] = make_int ( place + 1 );

	return true;
}

bool script::py_generator_send ( machine& m, const value& generator, const value& sent, value& out, bool& done ) {
	object* state = generator.ref;

	done = false;

	if ( state->role == py_generator_done ) {
		done = true;
		out = m.dialect == style::JAVASCRIPT ? make_undefined ( ) : make_none ( );

		return true;
	}

	if ( state->role == py_generator_running )
		return vm_raise ( m, "ValueError", "generator already executing" );

	if ( m.frames.count ( ) >= call_limit )
		return vm_raise ( m, "RecursionError", "maximum recursion depth exceeded" );

	int32_t base = py_generator_enter ( m, state, sent );
	int32_t depth = m.frames.count ( );

	if ( !vm_run ( m ) ) {
		py_generator_unwind ( m, base, depth );
		state->role = py_generator_done;

		return false;
	}

	out = vm_pop ( m );
	done = state->role == py_generator_done;

	return true;
}

int32_t script::py_generator_enter ( machine& m, object* state, const value& sent ) {
	bool resumed = state->role == py_generator_paused;

	m.stack.push ( state->held );

	int32_t base = m.stack.count ( );

	for ( const value& each : state->items )
		m.stack.push ( each );

	for ( object* each : state->ups ) {
		each->slot += base;
		each->open = true;
		m.stack [ each->slot ] = each->held;
		m.open_ups.push ( each );
	}

	state->ups.clear ( );

	if ( resumed )
		m.stack.push ( sent );

	frame& made = m.frames.emplace ( );

	made.proto = state->proto;
	made.closure = state->held.ref;
	made.pc = state->slot;
	made.base = base;
	made.made = nullptr;
	made.generator = state;
	state->role = py_generator_running;

	for ( int32_t i = 0; i + 1 < state->keys.count ( ); i += 2 ) {
		handler& back = m.handlers.emplace ( );

		back.frames = m.frames.count ( );
		back.stack = base + static_cast < int32_t > ( state->keys [ i ].whole );
		back.target = static_cast < int32_t > ( state->keys [ i + 1 ].whole );
	}

	state->keys.clear ( );

	return base;
}

void script::py_generator_unwind ( machine& m, int32_t base, int32_t depth ) {
	while ( !m.handlers.empty ( ) && m.handlers.back ( ).frames >= depth )
		m.handlers.pop ( );

	while ( m.frames.count ( ) >= depth ) {
		vm_close ( m, m.frames.back ( ).base );
		m.frames.pop ( );
	}

	m.stack.resize ( base > 0 ? base - 1 : 0 );
}

bool script::py_generator_throw ( machine& m, const value& generator, const value& error, value& out, bool& done ) {
	object* state = generator.ref;

	done = false;

	if ( state->role == py_generator_running )
		return vm_raise ( m, "TypeError", "Generator is already running" );

	if ( state->role != py_generator_paused ) {
		state->role = py_generator_done;
		done = true;

		return vm_throw ( m, error );
	}

	if ( m.frames.count ( ) >= call_limit )
		return vm_raise ( m, "RecursionError", "maximum recursion depth exceeded" );

	int32_t base = py_generator_enter ( m, state, m.dialect == style::JAVASCRIPT ? make_undefined ( ) : make_none ( ) );
	int32_t depth = m.frames.count ( );

	vm_throw ( m, error );

	if ( m.handlers.empty ( ) || m.handlers.back ( ).frames < depth || !vm_recover ( m ) ) {
		while ( !m.handlers.empty ( ) && m.handlers.back ( ).frames >= depth )
			m.handlers.pop ( );

		vm_close ( m, base );
		m.frames.pop ( );
		m.stack.resize ( base > 0 ? base - 1 : 0 );
		state->role = py_generator_done;
		done = true;

		return false;
	}

	if ( !vm_run ( m ) ) {
		py_generator_unwind ( m, base, depth );
		state->role = py_generator_done;
		done = true;

		return false;
	}

	out = vm_pop ( m );
	done = state->role == py_generator_done;

	return true;
}

bool script::py_generator_yield ( machine& m ) {
	value result = vm_pop ( m );
	frame& now = m.frames.back ( );
	object* state = now.generator;
	int32_t base = now.base;

	if ( !state )
		return vm_fatal ( m, "yield ran outside a generator" );

	int32_t depth = m.frames.count ( );
	int32_t first = m.handlers.count ( );

	while ( first > 0 && m.handlers [ first - 1 ].frames >= depth )
		first--;

	state->items.clear ( );
	state->keys.clear ( );

	for ( int32_t i = first; i < m.handlers.count ( ); i++ ) {
		state->keys.push ( make_int ( m.handlers [ i ].stack - base ) );
		state->keys.push ( make_int ( m.handlers [ i ].target ) );
	}

	while ( m.handlers.count ( ) > first )
		m.handlers.pop ( );

	for ( int32_t i = base; i < m.stack.count ( ); i++ )
		state->items.push ( m.stack [ i ] );

	state->slot = now.pc;
	state->role = py_generator_paused;
	state->ups.clear ( );

	for ( int32_t i = m.open_ups.count ( ) - 1; i >= 0; i-- ) {
		object* each = m.open_ups [ i ];

		if ( each->slot < base )
			continue;

		each->held = m.stack [ each->slot ];
		each->open = false;
		each->slot -= base;
		state->ups.push ( each );
		m.open_ups.remove_at ( i );
	}

	m.frames.pop ( );
	m.stack.resize ( base > 0 ? base - 1 : 0 );
	m.stack.push ( result );

	return true;
}

bool script::py_generator_call ( machine& m, py which, py_args& given, value& out ) {
	value self = given.count > 0 ? given.items [ 0 ] : make_none ( );
	value first = given.count > 1 ? given.items [ 1 ] : make_none ( );
	bool done = false;

	out = make_none ( );

	if ( self.type != kind::GENERATOR )
		return vm_raise ( m, "TypeError", "descriptor requires a 'generator' object" );

	if ( which == py::GEN_SEND ) {
		if ( given.count != 2 )
			return vm_raise ( m, "TypeError", "generator.send() takes exactly one argument" );

		if ( self.ref->role == py_generator_fresh && first.type != kind::NONE )
			return vm_raise ( m, "TypeError", "can't send non-None value to a just-started generator" );

		if ( !py_generator_send ( m, self, first, out, done ) )
			return false;

		if ( !done )
			return true;

		vm_raise ( m, "StopIteration", "" );
		map_put ( *m.memory, *m.thrown.ref, "value", out );

		return false;
	}

	if ( which == py::GEN_THROW ) {
		value error = first;

		if ( given.count < 2 )
			return vm_raise ( m, "TypeError", "throw expected at least 1 argument, got 0" );

		if ( first.type == kind::NATIVE && first.ref->native == py_base + static_cast < int32_t > ( py::EXCEPTION ) ) {
			value message = given.count > 2 ? given.items [ 2 ] : make_text ( *m.memory, "" );
			base::writer text;

			py_str ( message, text );
			error = make_error ( *m.memory, first.ref->text.get ( ), text.size ( ) ? text.get ( ) : "" );
		} else if ( first.type == kind::CLASS ) {
			if ( !py_call_value ( m, first, given.items + 2, given.count - 2, error ) )
				return false;
		}

		if ( !py_generator_throw ( m, self, error, out, done ) )
			return false;

		if ( done ) {
			vm_raise ( m, "StopIteration", "" );
			map_put ( *m.memory, *m.thrown.ref, "value", out );

			return false;
		}

		return true;
	}

	if ( self.ref->role != py_generator_paused ) {
		self.ref->role = py_generator_done;

		return true;
	}

	if ( py_generator_throw ( m, self, make_error ( *m.memory, "GeneratorExit", "" ), out, done ) ) {
		out = make_none ( );

		return done ? true : vm_raise ( m, "RuntimeError", "generator ignored GeneratorExit" );
	}

	if ( m.fatal || m.thrown.type != kind::ERROR || m.thrown.ref->held.type != kind::TEXT || !( m.thrown.ref->held.ref->text.is ( "GeneratorExit" ) || m.thrown.ref->held.ref->text.is ( "StopIteration" ) ) )
		return false;

	m.failed = false;
	m.error.clear ( );
	m.thrown = make_none ( );
	out = make_none ( );

	return true;
}

bool script::py_generator_drain ( machine& m, const value& generator, base::list < value >& out ) {
	for ( ;; ) {
		value got;
		bool done = false;

		if ( !py_generator_next ( m, generator, got, done ) )
			return false;

		if ( done )
			return true;

		out.push ( got );
	}
}