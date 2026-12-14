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

	if ( !vm_run ( m ) ) {
		state->role = py_generator_done;

		return false;
	}

	out = vm_pop ( m );
	done = state->role == py_generator_done;

	if ( done && m.dialect != style::JAVASCRIPT )
		out = make_none ( );

	return true;
}

bool script::py_generator_yield ( machine& m ) {
	value result = vm_pop ( m );
	frame& now = m.frames.back ( );
	object* state = now.generator;
	int32_t base = now.base;

	if ( !state )
		return vm_fatal ( m, "yield ran outside a generator" );

	state->items.clear ( );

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