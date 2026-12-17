#pragma once

#include "script/py_builtins/py_builtins.h"

namespace script {
	bool py_int_bytes ( machine& m, py which, py_args& given, value& out );

	bool py_number_method ( machine& m, py which, py_args& given, value& out );

	void py_number_attribute ( const value& owner, const char* name, value& out, bool& found );

	void py_whole_limbs ( const value& one, bool& negative, base::limbs& out );

	value py_pair ( machine& m, const value& a, const value& b );

	void py_float_hex ( double x, base::writer& out );

	bool py_float_from_hex ( machine& m, const char* text, int32_t size, double& out );
}