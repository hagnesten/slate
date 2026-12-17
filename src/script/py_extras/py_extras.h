#pragma once

#include "script/py_builtins/py_builtins.h"

namespace script {
	bool py_extra_call ( machine& m, py which, py_args& given, value& out );

	bool py_hash_value ( machine& m, const value& one, int64_t& out );

	bool py_holds_instance ( const value& one );

	bool py_key_equal ( machine& m, const value& a, const value& b, bool& out );

	bool py_map_find ( machine& m, const object& map, const value& key, int32_t& out );

	bool py_callable ( const value& one );

	bool py_hidden_key ( const value& key );

	void py_names_of ( const value& one, base::list < value >& out );
}