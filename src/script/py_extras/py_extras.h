#pragma once

#include "script/py_builtins/py_builtins.h"

namespace script {
	bool py_extra_call ( machine& m, py which, py_args& given, value& out );

	bool py_hash_value ( machine& m, const value& one, int64_t& out );

	bool py_callable ( const value& one );

	void py_names_of ( const value& one, base::list < value >& out );
}