#pragma once

#include "script/runner/runner.h"
#include "script/vm/vm.h"
#include "script/ast/ast.h"

namespace script {
	enum class debug_mode : int32_t {
		CONTINUE,
		OVER,
		INTO,
		OUT
	};

	struct debug_variable {
		base::text name;
		base::text shown;
		bool global = false;
	};

	struct debug_call {
		base::text function;
		int32_t line = 0;
		bool own = false;
	};

	struct debug_session {
		bool active = false;
		bool paused = false;
		bool finished = false;
		bool ok = false;
		bool drained = false;
		bool holding = false;
		language which = language::SSC;
		base::text file;
		tree parsed;
		tree prelude;
		program code;
		heap memory;
		machine m;
		base::writer output;
		base::writer error;
		base::writer last;
		base::list < int32_t > breaks;
		base::list < base::text > names;
		base::list < value > roots;
		int32_t line = 0;
		int32_t depth = 0;
		int64_t steps = 0;
		int32_t evaluations = 0;
	};

	extern debug_session debug_now;

	extern const char* const debug_mode_names [ 4 ];

	bool debug_mode_find ( const char* name, debug_mode& out );

	void debug_stop ( );

	bool debug_parse ( language which, const char* source, tree& into, base::writer& error );

	bool debug_start ( language which, const char* source, const char* file, const base::list < int32_t >& breaks, debug_mode first, base::writer& error );

	bool debug_place ( const machine& m, int32_t index, int32_t& line );

	bool debug_breaks_at ( int32_t line );

	void debug_finish ( bool ran );

	bool debug_resume ( debug_mode mode );

	void debug_show ( const value& one, base::writer& out );

	void debug_variables ( base::list < debug_variable >& out );

	void debug_calls ( base::list < debug_call >& out );

	bool debug_global_take ( object& globals, const char* name, value& kept, bool& had );

	bool debug_eval ( const char* text, base::writer& out );

	void debug_break ( int32_t line, bool on );
}