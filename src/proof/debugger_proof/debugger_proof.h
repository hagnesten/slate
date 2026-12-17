#pragma once

#include "base/json/json.h"

namespace proof {
	bool debug_call ( const char* name, const char* arguments, base::json& result );

	const char* debug_variable ( const base::json& result, const char* name );

	bool scripts_debug_and_step ( );

	bool scripts_debug_python_and_stop ( );

	bool scripts_folders_run_at_startup ( );
}