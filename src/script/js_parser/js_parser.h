#pragma once

#include "script/ssc_parser/ssc_parser.h"

namespace script {
	struct js_class_scope {
		base::text parent;
		bool derived = false;
	};

	struct js_parser {
		parser at;
		base::list < js_class_scope > classes;
		int32_t hidden = 0;
		base::list < int32_t > pending_lets;
		base::list < int32_t > prologue_owners;
		base::list < int32_t > prologue_items;
		base::list < int32_t > trailing;
		bool split_lines = false;
	};

	bool js_word ( js_parser& p, const char* word );

	bool js_mark ( js_parser& p, const char* mark );

	bool js_take ( js_parser& p, const char* mark );

	bool js_expect ( js_parser& p, const char* mark );

	int32_t js_fail ( js_parser& p, const char* message );

	bool js_reserved ( const char* word );

	int32_t js_node ( js_parser& p, node_kind kind );

	int32_t js_name ( js_parser& p, const char* name );

	int32_t js_text_node ( js_parser& p, const char* text );

	int32_t js_call_named ( js_parser& p, const char* name );

	bool js_private_name ( js_parser& p, base::text& out );

	void js_end ( js_parser& p );

	int32_t js_template ( js_parser& p, const token& part );

	int32_t js_tagged ( js_parser& p, int32_t tag, const token& part );

	bool js_template_parts ( js_parser& p, const token& part, base::list < int32_t >& cooked, base::list < int32_t >& raw, base::list < int32_t >& values );

	bool js_arrow_ahead ( js_parser& p );

	void js_pattern_declare ( js_parser& p, int32_t pattern, int32_t value, bool fixed, base::list < int32_t >& statements );

	void js_prologue ( js_parser& p, int32_t function, int32_t body );

	int32_t js_params ( js_parser& p, int32_t function );

	int32_t js_function_body ( js_parser& p, int32_t function );

	int32_t js_function ( js_parser& p, bool method, bool arrow );

	int32_t js_class ( js_parser& p, bool statement );

	int32_t js_array ( js_parser& p );

	int32_t js_object ( js_parser& p );

	int32_t js_primary ( js_parser& p );

	int32_t js_arguments ( js_parser& p, int32_t call );

	int32_t js_member ( js_parser& p, bool allow_call );

	int32_t js_postfix ( js_parser& p );

	int32_t js_unary ( js_parser& p );

	int32_t js_power ( js_parser& p );

	int32_t js_binary ( js_parser& p, int32_t rank );

	int32_t js_logic ( js_parser& p, int32_t rank );

	int32_t js_conditional ( js_parser& p );

	int32_t js_assignment ( js_parser& p );

	int32_t js_async ( js_parser& p, int32_t made );

	int32_t js_expression ( js_parser& p );

	int32_t js_increment ( js_parser& p, int32_t target, op how, bool postfix );

	void js_declaration ( js_parser& p, int32_t block, bool loop_head );

	int32_t js_block ( js_parser& p );

	int32_t js_for ( js_parser& p );

	int32_t js_switch ( js_parser& p );

	int32_t js_try ( js_parser& p );

	void js_statement ( js_parser& p, int32_t block );

	bool js_parse ( const char* source, tree& out, base::writer& error );

	bool js_parse_with ( const char* source, tree& out, base::writer& error, bool split_lines );

	bool js_line_break ( js_parser& p );
}