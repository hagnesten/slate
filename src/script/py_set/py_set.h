#pragma once

#include "script/py_builtins/py_builtins.h"

namespace script {
	value py_set_make ( heap& memory, bool frozen );

	bool py_hashable ( machine& m, const value& item );

	bool py_set_add ( machine& m, object& into, const value& item );

	bool py_set_fill ( machine& m, object& into, const value& from );

	bool py_set_of ( machine& m, const value& from, value& out );

	bool py_set_has ( const object& set, const value& item );

	void py_set_remove ( object& set, int32_t at );

	bool py_set_combine ( machine& m, py which, const value& self, const value* others, int32_t count, value& out );

	bool py_set_call ( machine& m, py which, py_args& given, value& out );

	bool py_set_binary ( machine& m, op how, const value& a, const value& b, value& out, bool& handled );
}