#include "script/py_generator/py_generator.h"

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

	if ( done && m.dialect != style::JAVASCRIPT )
		out = make_none ( );

	return true;
}

int32_t script::py_generator_enter ( machine& m, object* state, const value& sent ) {
	bool resumed = state->role == py_generator_paused;

	m.stack.push ( state->held );

	int32_t base = m.stack.count ( );

	for ( const value& each : state->items )
		m.stack.push ( each );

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
	vm_close ( m, base );
	m.frames.pop ( );
	m.stack.resize ( base > 0 ? base - 1 : 0 );
	m.stack.push ( result );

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