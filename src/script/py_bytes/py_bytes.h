#pragma once

#include "script/py_builtins/py_builtins.h"

namespace script {
	value py_latin ( machine& m, const char* data, int32_t size );

	void py_unlatin ( const char* text, int32_t size, base::list < char >& out );

	value py_from_latin ( machine& m, const value& result, bool frozen );

	bool py_byte_value ( machine& m, const value& one, char& out );

	bool py_bytes_fill ( machine& m, const value& source, base::list < char >& out );

	bool py_bytes_make ( machine& m, py which, py_args& given, value& out );

	py py_bytes_twin ( py which );

	bool py_bytes_bridge ( machine& m, py which, py_args& given, value& out );

	bool py_bytes_case ( machine& m, py which, const value& self, value& out );

	bool py_bytes_split_blank ( machine& m, py which, py_args& given, value& out );

	bool py_bytes_lines ( machine& m, py_args& given, value& out );

	bool py_bytes_change ( machine& m, py which, py_args& given, value& out );

	bool py_bytes_hex ( machine& m, py_args& given, value& out );

	bool py_bytes_from_hex ( machine& m, py_args& given, value& out );

	bool py_bytes_join ( machine& m, py_args& given, value& out );

	bool py_bytes_translate ( machine& m, py which, py_args& given, value& out );

	bool py_bytes_coded ( machine& m, py which, py_args& given, value& out );

	bool py_bytes_method ( machine& m, py which, py_args& given, value& out );

	bool py_bytes_index ( machine& m, const value& from, const value& key, value& out );

	bool py_bytes_store ( machine& m, value& into, const value& key, const value& item );

	bool py_bytes_contains ( machine& m, const value& where, const value& item, bool& out );

	bool py_bytes_binary ( machine& m, op how, const value& a, const value& b, value& out, bool& handled );

	bool py_bytes_blank ( char letter );
}