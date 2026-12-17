#pragma once

#include "script/py_builtins/py_builtins.h"

namespace script {
	constexpr int32_t py_twister_size = 624;

	bool py_twister_call ( machine& m, py which, py_args& given, value& out );

	bool py_twister_state ( machine& m, const value& state );

	void py_twister_seed ( base::list < value >& state, const base::limbs& key );

	uint32_t py_twister_next ( base::list < value >& state );

	bool py_twister_key ( machine& m, const value& seed, base::limbs& key );
}