#pragma once

#include "script/py_builtins/py_builtins.h"

namespace script {
	bool py_payload ( const value& one, value& out );

	int32_t py_builtin_kind ( const value& cls );

	bool py_builtin_layout ( int32_t kind_of );

	bool py_builtin_mutable ( int32_t kind_of );

	bool py_builtin_has ( int32_t kind_of, const char* name );

	value py_builtin_type ( machine& m, int32_t kind_of );

	bool py_call_named ( machine& m, const value& callee, const value* args, int32_t count, bool named, value& out );

	bool py_payload_build ( machine& m, int32_t kind_of, const value* args, int32_t count, bool named, value& out );

	bool py_payload_new ( machine& m, const value& cls, const value* args, int32_t count, bool named, value& out );

	bool py_value_init ( machine& m, int32_t kind_of, const value& payload, const value* args, int32_t count, bool named );

	bool py_payload_init ( machine& m, const value& self, const value* args, int32_t count, bool named );

	bool py_payload_dunder ( machine& m, const value& self, const value& payload, const char* name, const value* args, int32_t count, bool named, value& out, bool& found );

	int32_t py_kind_named ( const char* name );

	bool py_type_new ( machine& m, py_args& given, value& out );

	bool py_object_dunder ( machine& m, const value& self, const char* name, const value* args, int32_t count, value& out, bool& found );

	bool py_object_has ( const char* name );

	bool py_type_dunder ( machine& m, py_args& given, value& out );

	bool py_value_dunder ( machine& m, int32_t kind_of, const value& payload, const char* name, const value* args, int32_t count, bool named, value& out, bool& found );

	int32_t py_in_place_index ( const char* name, op& how );

	bool py_in_place ( machine& m, op how, value& left, const value& right, value& out, bool& handled );

	bool py_unwraps ( py which );

	void py_unwrap_all ( value* args, int32_t count );
}