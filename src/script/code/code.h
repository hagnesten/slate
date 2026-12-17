#pragma once

#include "script/value/value.h"

namespace script {
	enum class code_op : int32_t {
		CONSTANT,
		NONE_VALUE,
		TRUE_VALUE,
		FALSE_VALUE,
		POP,
		DUP,
		GET_LOCAL,
		SET_LOCAL,
		GET_UP,
		SET_UP,
		GET_GLOBAL,
		SET_GLOBAL,
		UNARY,
		BINARY,
		JUMP,
		JUMP_FALSE,
		JUMP_FALSE_KEEP,
		JUMP_TRUE_KEEP,
		CALL,
		METHOD,
		RETURN,
		CLOSURE,
		CLOSE,
		LIST,
		MAP,
		INDEX,
		SET_INDEX,
		MEMBER,
		SET_MEMBER,
		NEXT,
		SWAP,
		TRY,
		UNTRY,
		RAISE,
		MATCH,
		DEFAULT,
		TUPLE,
		MODULE,
		APPEND,
		UNPACK,
		NEW,
		JUMP_NULLISH,
		JUMP_PRESENT_KEEP,
		PUSH_INTO,
		EXTEND,
		MERGE,
		APPLY,
		DELETE_MEMBER,
		DELETE_INDEX,
		DEFINE,
		GET_GLOBAL_SOFT,
		YIELD,
		KEEP_DEFAULTS,
		DEFAULT_KEPT,
		DELEGATE_START,
		DELEGATE_STEP,
		MATCH_TYPES
	};

	constexpr int32_t code_in_place = 0x100;

	struct local_span {
		base::text name;
		int32_t slot = 0;
		int32_t from = 0;
		int32_t to = -1;
	};

	struct proto {
		base::text name;
		int32_t params = 0;
		int32_t required = 0;
		bool takes_this = false;
		bool rest = false;
		bool generator = false;
		bool async = false;
		bool async_generator = false;
		int32_t arguments_slot = -1;
		int32_t star_at = -1;
		int32_t keywords_at = -1;
		int32_t keyword_from = -1;
		int32_t locals = 0;
		int32_t file = 0;
		base::list < base::text > param_names;
		base::list < base::text > local_names;
		base::list < int32_t > code;
		base::list < int32_t > lines;
		base::list < int32_t > columns;
		base::list < int32_t > file_marks;
		base::list < value > constants;
		base::list < int32_t > up_local;
		base::list < int32_t > up_index;
		base::list < base::text > up_names;
		base::list < local_span > spans;
	};

	struct program {
		style dialect = style::SSC;
		base::list < proto > protos;
		base::list < base::text > files;
		heap constants;
	};

	int32_t code_emit ( proto& into, code_op what, int32_t line, int32_t column );

	void code_arg ( proto& into, int32_t argument );

	int32_t code_constant ( proto& into, const value& item );

	const char* code_name ( code_op what );

	int32_t code_operands ( code_op what );
}