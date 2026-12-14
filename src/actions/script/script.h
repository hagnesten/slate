#pragma once

#include "base/json/json.h"

namespace actions {
	bool script_parse ( const char* line, int32_t size, base::text& name, base::json& args, base::writer& error );

	bool script_line ( const char* line, int32_t size, base::writer& out );

	bool script_sets_context ( const char* line, int32_t size );

	int32_t script_run ( const char* text, base::writer& out );

	int32_t script_run_with ( const char* text, base::writer& out, bool stop_any, int32_t& stopped );
}