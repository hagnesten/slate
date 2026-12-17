#pragma once

#include "script/ast/ast.h"
#include "script/ssc_lexer/ssc_lexer.h"

namespace script {
	struct parser {
		base::list < token > tokens;
		int32_t at = 0;
		tree* out = nullptr;
		base::writer* error = nullptr;
		bool failed = false;
		int32_t depth = 0;
		base::list < base::text > classes;
		base::list < base::text > selves;
		bool class_body = false;
		int32_t function_depth = 0;
		int32_t annotations = 0;
		int32_t with_serial = 0;
		int32_t async_depth = 0;
		bool async_next = false;
		bool async_yielded = false;
	};

	constexpr int32_t parser_depth_limit = 400;

	const token& parser_peek ( const parser& from, int32_t ahead );

	bool parser_is ( const parser& from, const char* mark );

	bool parser_word ( const parser& from, const char* word );

	bool parser_keyword ( const char* word );

	int32_t parser_fail ( parser& from, const char* message );

	bool parser_take ( parser& from, const char* mark );

	bool parser_expect ( parser& from, const char* mark );

	int32_t parser_node ( parser& from, node_kind kind );

	int32_t binary_rank ( const parser& from, op& how );

	int32_t parse_primary ( parser& from );

	int32_t parse_postfix ( parser& from );

	int32_t parse_unary ( parser& from );

	int32_t parse_binary ( parser& from, int32_t rank );

	int32_t parse_pick ( parser& from );

	int32_t parse_expression ( parser& from );

	int32_t parse_function ( parser& from, bool named );

	int32_t parse_block ( parser& from );

	int32_t parse_let ( parser& from );

	int32_t parse_for ( parser& from );

	int32_t parse_switch ( parser& from );

	int32_t parse_statement ( parser& from );

	void parser_end ( parser& from );

	bool ssc_parse ( const char* source, tree& out, base::writer& error );
}