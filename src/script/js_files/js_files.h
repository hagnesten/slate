#pragma once

#include "script/js_builtins/js_builtins.h"

namespace script {
	void js_file_path ( machine& m, const value* args, int32_t count, base::writer& out );

	bool js_file_call ( machine& m, js which, value* args, int32_t count, value& out );
}