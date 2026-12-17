#pragma once

#include "script/py_builtins/py_builtins.h"

namespace script {
	bool py_os_fail ( machine& m, const char* type, int32_t number, const char* reason, const char* path );

	bool py_text_arg ( machine& m, const value& one, const char*& out );

	bool py_system_call ( machine& m, py_args& given, value& out );
}