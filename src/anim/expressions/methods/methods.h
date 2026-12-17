#pragma once

#include "anim/expressions/run/run.h"

namespace anim {
	constexpr int32_t method_callable = 3;

	bool method_known ( value_kind receiver, const char* name );

	value method_bind ( const value& receiver, const char* name );

	value method_call ( run_state& state, const value& callee, const base::list < value >& args );

	value method_text ( const char* from, int32_t count );

	int32_t method_index ( double at, int32_t size, int32_t fallback );

	void method_fill ( const value& with, int32_t length, base::writer& out );
}