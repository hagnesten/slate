#pragma once

#include "script/py_builtins/py_builtins.h"

namespace script {
	value py_unicodedata_text ( machine& m, const base::list < uint32_t >& codes );

	bool py_unicodedata_call ( machine& m, py_args& given, value& out );
}