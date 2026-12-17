#pragma once

#include "script/vm/vm.h"
#include "script/py_builtins/py_builtins.h"

namespace script {
	constexpr int32_t py_generator_fresh = 0;

	constexpr int32_t py_generator_paused = 1;

	constexpr int32_t py_generator_running = 2;

	constexpr int32_t py_generator_done = 3;

	value py_generator_make ( machine& m, const value& callee, int32_t base, int32_t locals );

	bool py_generator_next ( machine& m, const value& generator, value& out, bool& done );

	bool py_generator_resume ( machine& m, const value& generator, const value& sent, value& out, bool& done );

	bool py_generator_send ( machine& m, const value& generator, const value& sent, value& out, bool& done );

	bool py_delegate_start ( machine& m, value& from );

	bool py_delegate_step ( machine& m, const value& holder, const value& sent, value& out, bool& done );

	bool py_generator_throw ( machine& m, const value& generator, const value& error, value& out, bool& done );

	int32_t py_generator_enter ( machine& m, object* state, const value& sent );

	void py_generator_unwind ( machine& m, int32_t base, int32_t depth );

	bool py_generator_yield ( machine& m );

	bool py_generator_drain ( machine& m, const value& generator, base::list < value >& out );

	bool py_generator_call ( machine& m, py which, py_args& given, value& out );
}