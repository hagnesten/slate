#pragma once

#include "base/list/list.h"
#include "base/text/text.h"

namespace script {
	constexpr int64_t text_bytes_mark = 16;

	enum class node_kind : int32_t {
		INT,
		REAL,
		TEXT,
		TRUE_VALUE,
		FALSE_VALUE,
		NONE_VALUE,
		NAME,
		LIST,
		MAP,
		UNARY,
		BINARY,
		AND,
		OR,
		PICK,
		ASSIGN,
		INDEX,
		MEMBER,
		CALL,
		NAMED,
		FUNCTION,
		LET,
		BLOCK,
		IF,
		WHILE,
		FOR,
		FOR_IN,
		SWITCH,
		CASE,
		BREAK,
		CONTINUE,
		RETURN,
		EXPRESSION,
		INCLUDE,
		PROGRAM,
		TRY,
		HANDLER,
		RAISE,
		COMPREHENSION,
		TUPLE,
		IMPORT,
		NEW,
		SPREAD,
		DELETE,
		THIS,
		YIELD,
		SEQUENCE,
		CHAIN,
		LABEL
	};

	enum class op : int32_t {
		NONE,
		ADD,
		SUBTRACT,
		MULTIPLY,
		DIVIDE,
		REMAINDER,
		POWER,
		NEGATE,
		NOT,
		BIT_NOT,
		BIT_AND,
		BIT_OR,
		BIT_XOR,
		SHIFT_LEFT,
		SHIFT_RIGHT,
		EQUAL,
		NOT_EQUAL,
		LESS,
		LESS_EQUAL,
		GREATER,
		GREATER_EQUAL,
		FLOOR_DIVIDE,
		IN,
		NOT_IN,
		IS,
		IS_NOT,
		STRICT_EQUAL,
		STRICT_NOT_EQUAL,
		INSTANCE_OF,
		HAS,
		TYPE_OF,
		VOID,
		UNSIGNED_SHIFT
	};

	struct node {
		node_kind kind = node_kind::NONE_VALUE;
		op how = op::NONE;
		int32_t line = 0;
		int32_t column = 0;
		int64_t whole = 0;
		double real = 0.0;
		base::text text;
		base::list < int32_t > kids;
	};

	struct tree {
		base::list < node > nodes;
		base::text file;
		int32_t root = -1;
	};

	int32_t tree_add ( tree& into, node_kind kind, int32_t line, int32_t column );

	void tree_kid ( tree& into, int32_t parent, int32_t kid );
}