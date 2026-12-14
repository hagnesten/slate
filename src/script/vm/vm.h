#pragma once

#include "script/code/code.h"
#include "script/ast/ast.h"

namespace script {
	struct frame {
		int32_t proto = 0;
		object* closure = nullptr;
		int32_t pc = 0;
		int32_t base = 0;
		int32_t at = 0;
	};

	struct machine {
		program* code = nullptr;
		heap* memory = nullptr;
		base::list < value > stack;
		base::list < frame > frames;
		base::list < object* > open_ups;
		object* globals = nullptr;
		object* natives = nullptr;
		int64_t steps = 0;
		int64_t step_limit = 200000000;
		base::writer* output = nullptr;
		base::writer error;
		bool failed = false;
		value last;
	};

	constexpr int32_t call_limit = 400;

	constexpr int32_t stack_limit = 1000000;

	bool vm_fail ( machine& m, const char* message );

	bool vm_fail_with ( machine& m, const char* message, const value& one );

	value vm_native ( machine& m, const value& name );

	value vm_pop ( machine& m );

	value& vm_top ( machine& m, int32_t below );

	object* vm_capture ( machine& m, int32_t slot );

	void vm_close ( machine& m, int32_t from );

	bool vm_unary ( machine& m, op how, const value& one, value& out );

	bool vm_int_math ( machine& m, op how, int64_t a, int64_t b, value& out );

	bool vm_binary ( machine& m, op how, const value& a, const value& b, value& out );

	bool vm_index ( machine& m, const value& from, const value& key, value& out );

	bool vm_set_index ( machine& m, value& into, const value& key, const value& item );

	bool vm_arrange ( machine& m, const proto& callee, int32_t base, int32_t& count, bool named );

	bool vm_call ( machine& m, int32_t count, bool named );

	bool vm_run ( machine& m );

	bool vm_start ( machine& m, program& code, heap& memory, object* globals );
}