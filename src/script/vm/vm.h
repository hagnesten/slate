#pragma once

#include "script/code/code.h"
#include "script/ast/ast.h"
#include "script/jit/jit_types/jit_types.h"
#include "base/regex/regex.h"

namespace script {
	struct regex_cache {
		base::text source;
		bool bytes = false;
		int64_t flags = 0;
		int32_t final_flags = 0;
		base::regex compiled;
	};

	struct frame {
		int32_t proto = 0;
		object* closure = nullptr;
		int32_t pc = 0;
		int32_t base = 0;
		int32_t at = 0;
		object* made = nullptr;
		object* generator = nullptr;
	};

	struct handler {
		int32_t frames = 0;
		int32_t stack = 0;
		int32_t target = 0;
	};

	struct handled_entry {
		value error;
		int32_t frames = 0;
		int32_t base = 0;
		int32_t proto = 0;
	};

	struct machine {
		program* code = nullptr;
		heap* memory = nullptr;
		style dialect = style::SSC;
		base::list < value > stack;
		base::list < frame > frames;
		base::list < object* > open_ups;
		base::list < handler > handlers;
		object* globals = nullptr;
		object* natives = nullptr;
		int64_t steps = 0;
		int64_t step_limit = 200000000;
		base::writer* output = nullptr;
		base::writer error;
		bool failed = false;
		bool fatal = false;
		bool named_native = false;
		uint64_t seed = 0x2545f4914f6cdd1dull;
		value thrown;
		base::list < handled_entry > handled;
		value last;
		bool jit = false;
		bool skip_meta = false;
		base::list < jit_code > jitted;
		base::list < regex_cache > regexes;
		int32_t runs = 0;
		bool waiting = false;
		bool collect_inside = false;
		int64_t collect_at = 0;
		int64_t collections = 0;
	};

	constexpr int64_t collect_least = 64ll * 1024ll * 1024ll;

	constexpr int32_t call_limit = 400;

	constexpr int32_t stack_limit = 1000000;

	constexpr int32_t error_type_count = 68;

	extern const char* const error_types [ error_type_count ];

	extern const int32_t error_parents [ error_type_count ];

	bool error_matches ( const char* have, const char* wanted );

	void vm_locate ( machine& m, base::writer& out );

	bool vm_raise ( machine& m, const char* type, const char* message );

	void vm_keep_frames ( machine& m, const value& error );

	bool vm_fatal ( machine& m, const char* message );

	bool vm_throw ( machine& m, const value& error );

	bool vm_recover ( machine& m );

	bool vm_fail ( machine& m, const char* message );

	bool vm_fail_with ( machine& m, const char* message, const value& one );

	bool vm_type_error ( machine& m, const char* python, const char* ssc );

	value vm_missing ( );

	bool vm_is_missing ( const value& one );

	value vm_native ( machine& m, const value& name );

	value vm_pop ( machine& m );

	value& vm_top ( machine& m, int32_t below );

	object* vm_capture ( machine& m, int32_t slot );

	void vm_close ( machine& m, int32_t from );

	bool vm_unary ( machine& m, op how, const value& one, value& out );

	bool vm_int_math ( machine& m, op how, int64_t a, int64_t b, value& out );

	bool vm_contains ( machine& m, const value& where, const value& item, bool& out );

	bool vm_binary ( machine& m, op how, const value& a, const value& b, value& out );

	bool vm_index ( machine& m, const value& from, const value& key, value& out );

	bool vm_set_index ( machine& m, value& into, const value& key, const value& item );

	bool vm_member ( machine& m, const value& owner, const value& name, value& out );

	bool vm_arrange ( machine& m, const proto& callee, int32_t base, int32_t& count, bool named );

	bool vm_call ( machine& m, int32_t count, bool named, bool receiver = false );

	bool vm_truthy ( const machine& m, const value& one );

	bool vm_new ( machine& m, int32_t count );

	bool vm_step ( machine& m );

	void vm_collect ( machine& m );

	bool vm_run ( machine& m );

	bool vm_start ( machine& m, program& code, heap& memory, object* globals );
}