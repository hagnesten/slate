#pragma once

#include "script/js_builtins/js_builtins.h"

namespace script {
	constexpr int32_t js_role_proxy = 15;

	bool js_is_proxy ( const value& one );

	bool js_proxy_callable ( const value& one );

	value js_proxy_target ( const value& one );

	bool js_proxy_run ( machine& m, const char* verb, const value& proxy, const value* args, int32_t count, value& out );

	bool js_proxy_enter ( machine& m, int32_t base, int32_t count, bool receiver, bool constructing );

	bool js_construct ( machine& m, const value& callee, const value* args, int32_t count, value& out );

	bool js_proxy_plain ( machine& m, value& one );

	bool js_proxy_call ( machine& m, js which, value* args, int32_t count, value& out );
}