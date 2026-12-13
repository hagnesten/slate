#pragma once

#include "anim/expressions/lexer/lexer.h"

namespace anim {
	enum class node_kind : int32_t {
		NUMBER,
		STRING,
		NAME,
		ARRAY,
		UNARY,
		BINARY,
		TERNARY,
		MEMBER,
		INDEX,
		CALL,
		ASSIGN,
		DECLARE,
		BLOCK,
		IF,
		WHILE,
		FOR,
		FUNCTION,
		RETURN,
		OBJECT
	};

	struct node {
		node_kind kind = node_kind::NUMBER;
		double number = 0.0;
		base::text name;
		int32_t a = -1;
		int32_t b = -1;
		int32_t c = -1;
		int32_t d = -1;
		base::list < int32_t > items;
	};

	struct program {
		base::list < node > nodes;
		int32_t root = -1;
		base::text error;
	};

	struct parser {
		const base::list < token >* tokens = nullptr;
		int32_t at = 0;
		program* out = nullptr;
		int32_t depth = 0;
	};

	const token& parse_peek ( const parser& p );

	bool parse_is ( const parser& p, const char* mark );

	bool parse_take ( parser& p, const char* mark );

	int32_t parse_fail ( parser& p, const char* what );

	int32_t parse_node ( parser& p, node_kind kind );

	int32_t parse_function ( parser& p, bool named );

	int32_t parse_object ( parser& p );

	int32_t parse_primary ( parser& p );

	int32_t parse_postfix ( parser& p );

	int32_t parse_unary ( parser& p );

	int32_t parse_binary ( parser& p, int32_t level );

	int32_t parse_ternary ( parser& p );

	int32_t parse_assign ( parser& p );

	int32_t parse_statement ( parser& p );

	int32_t parse_block ( parser& p, bool braces );

	bool parse_program ( const char* source, program& out );
}