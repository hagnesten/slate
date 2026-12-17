#pragma once

#include "script/ast/ast.h"
#include "script/code/code.h"

namespace script {
	struct local_slot {
		base::text name;
		int32_t depth = 0;
		bool captured = false;
		bool fixed = false;
		bool early = false;
	};

	struct loop_mark {
		base::list < int32_t > breaks;
		base::list < int32_t > continues;
		int32_t slot_base = 0;
		int32_t tries = 0;
		bool choice = false;
		bool labeled_block = false;
		base::text label;
		int32_t closer = -1;
	};

	struct final_mark {
		int32_t block = -1;
		int32_t tries = 0;
	};

	struct function_state {
		int32_t proto = 0;
		int32_t parent = -1;
		base::list < local_slot > locals;
		base::list < base::text > up_names;
		base::list < loop_mark > loops;
		int32_t depth = 0;
		int32_t tries = 0;
		base::list < int32_t > errors;
		base::list < final_mark > finals;
		bool top = false;
		bool class_scope = false;
		base::text pending_label;
		base::list < base::list < int32_t > > chains;
	};

	struct compiler {
		program* out = nullptr;
		tree* source = nullptr;
		base::list < function_state > states;
		base::writer* error = nullptr;
		bool failed = false;
		base::list < base::text > included;
		base::text folder;
		int32_t include_depth = 0;
		base::list < base::text > fixed_globals;
	};

	constexpr int32_t include_limit = 16;

	constexpr int32_t local_limit = 250;

	function_state& compiler_state ( compiler& c );

	proto& compiler_proto ( compiler& c );

	const node& compiler_node ( compiler& c, int32_t at );

	bool compiler_fail ( compiler& c, int32_t at, const char* message );

	int32_t compiler_emit ( compiler& c, code_op what, int32_t at );

	int32_t compiler_jump ( compiler& c, code_op what, int32_t at );

	void compiler_patch ( compiler& c, int32_t operand );

	void compiler_patch_to ( compiler& c, int32_t operand, int32_t target );

	int32_t compiler_here ( compiler& c );

	int32_t compiler_text ( compiler& c, const char* text );

	int32_t local_declare ( compiler& c, const char* name, int32_t at );

	void local_span_close ( proto& owner, int32_t slot );

	int32_t local_find ( const function_state& state, const char* name );

	int32_t up_find ( compiler& c, int32_t state, const char* name );

	void scope_begin ( compiler& c );

	void scope_end ( compiler& c );

	void compile_name_get ( compiler& c, int32_t at, const char* name );

	bool name_fixed ( compiler& c, const char* name );

	void compile_name_set ( compiler& c, int32_t at, const char* name );

	void compile_args ( compiler& c, int32_t call, int32_t first, int32_t& count, bool& named );

	void compile_assign ( compiler& c, int32_t at );

	void compile_expression ( compiler& c, int32_t at );

	bool compile_spreads ( compiler& c, int32_t at );

	int32_t compile_finals ( compiler& c, int32_t at, int32_t floor );

	void compile_python_spread_call ( compiler& c, int32_t at );

	void compile_spread_list ( compiler& c, int32_t at, int32_t first );

	void compile_object ( compiler& c, int32_t at );

	void compile_function ( compiler& c, int32_t at );

	void compile_block ( compiler& c, int32_t at );

	void compile_loop_exit ( compiler& c, int32_t at, bool leave );

	void compile_for ( compiler& c, int32_t at );

	void compile_for_in ( compiler& c, int32_t at );

	void compile_for_await ( compiler& c, int32_t at );

	void compiler_loop_open ( compiler& c, bool choice );

	void compile_close_loops ( compiler& c, int32_t at, int32_t down_to, bool including );

	void compile_label ( compiler& c, int32_t at );

	int32_t compile_chain_skip ( compiler& c, int32_t at, code_op what );

	void compile_hoist ( compiler& c, int32_t at, base::list < base::text >& names );

	bool compile_mentions ( compiler& c, int32_t at, const char* name );

	void compile_switch ( compiler& c, int32_t at );

	void compile_include ( compiler& c, int32_t at );

	int32_t compile_temp ( compiler& c, int32_t at, const char* name );

	void compile_store ( compiler& c, int32_t target );

	void compile_declare_targets ( compiler& c, int32_t target );

	void compile_try ( compiler& c, int32_t at );

	void compile_raise ( compiler& c, int32_t at );

	void compile_clause ( compiler& c, int32_t at, int32_t clause, int32_t result );

	void compile_comprehension ( compiler& c, int32_t at );

	void compile_import ( compiler& c, int32_t at );

	void compile_loop_start ( compiler& c );

	void compile_statement ( compiler& c, int32_t at );

	void compile_nothing ( compiler& c, int32_t at );

	void compile_tree ( compiler& c, tree& source );

	bool compile_program ( tree& source, program& out, const char* file, const char* folder, base::writer& error, tree* prelude = nullptr );

	bool compile_more ( tree& source, int32_t function, program& out, base::writer& error, int32_t& made );
}