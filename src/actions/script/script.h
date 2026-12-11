#pragma once

#include "base/json/json.h"

namespace actions {
	bool script_parse ( const char* line, int32_t size, base::text& name, base::json& args, base::writer& error );

	bool script_line ( const char* line, int32_t size, base::writer& out );

	int32_t script_run ( const char* text, base::writer& out );
}