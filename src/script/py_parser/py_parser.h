#pragma once

#include "script/ssc_parser/ssc_parser.h"

namespace script {
	bool py_is_word ( const parser& from, const char* word );

	bool py_keyword ( const char* word );

	bool py_end_of_line ( const parser& from );

	int32_t py_fail ( parser& from, const char* message );

	bool py_expect ( parser& from, const char* mark );

	int32_t py_text ( parser& from, node_kind kind, const char* text );

	int32_t py_call ( parser& from, const char* name, int32_t first, int32_t second );

	int32_t py_format ( parser& from, const token& part );

	int32_t py_strings ( parser& from );

	int32_t py_slice_item ( parser& from, int32_t* parts, bool& sliced );

	bool py_slice_target ( parser& from, int32_t target );

	bool py_comprehension_next ( parser& from );

	bool py_comprehension_waits ( parser& from, int32_t made );

	int32_t py_comprehension_finish ( parser& from, int32_t made, const char* kind );

	int32_t py_async_comprehension ( parser& from, int32_t made, const char* kind );

	int32_t py_yield_value ( parser& from );

	int32_t py_generator_expression ( parser& from, int32_t made );

	int32_t py_display_item ( parser& from );

	void py_dict_item ( parser& from, int32_t made );

	int32_t py_display ( parser& from, const char* close, node_kind kind );

	int32_t py_comprehension ( parser& from, int32_t element, int32_t value, const char* close );

	int32_t py_atom ( parser& from );

	int32_t py_slice ( parser& from, int32_t target );

	int32_t py_postfix ( parser& from );

	int32_t py_power ( parser& from );

	int32_t py_unary ( parser& from );

	int32_t py_binary ( parser& from, int32_t rank );

	int32_t py_compare ( parser& from );

	int32_t py_not ( parser& from );

	int32_t py_and ( parser& from );

	int32_t py_or ( parser& from );

	void py_tokens_text ( const parser& from, int32_t start, int32_t end, base::writer& out );

	int32_t py_thunk ( parser& from, int32_t expression );

	int32_t py_annotation_value ( parser& from, int32_t annotation, int32_t start, int32_t end );

	int32_t py_annotation_store ( parser& from, base::text name, int32_t annotation, int32_t start, int32_t end );

	void py_annotations_open ( parser& from, int32_t body );

	int32_t py_lambda ( parser& from );

	int32_t py_test ( parser& from );

	int32_t py_star_item ( parser& from, bool target );

	int32_t py_tests ( parser& from );

	int32_t py_target_list ( parser& from );

	void py_collect ( tree& from, int32_t at, base::list < base::text >& names, base::list < base::text >& outside );

	void py_add_name ( base::list < base::text >& names, const char* name );

	bool py_find_yield ( const tree& from, int32_t at, bool in_try, int32_t& guarded );

	int32_t py_def ( parser& from, int32_t decorators );

	int32_t py_class ( parser& from, int32_t decorators );

	int32_t py_suite ( parser& from );

	int32_t py_if ( parser& from );

	int32_t py_hidden_set ( parser& from, const char* name, int32_t value );

	int32_t py_hidden_method ( parser& from, const char* owner, const char* method );

	int32_t py_await_node ( parser& from, int32_t value );

	int32_t py_async_loop ( parser& from, int32_t target, int32_t source, int32_t body, int32_t otherwise );

	int32_t py_async_for ( parser& from );

	int32_t py_with_wrap ( parser& from, int32_t context, int32_t target, int32_t inner, int32_t serial, bool awaited );

	int32_t py_with ( parser& from, bool awaited );

	int32_t py_try ( parser& from );

	int32_t py_import ( parser& from );

	int32_t py_simple ( parser& from );

	void py_line ( parser& from, int32_t block );

	void py_statement ( parser& from, int32_t block );

	bool py_parse ( const char* source, tree& out, base::writer& error );
}