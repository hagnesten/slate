#pragma once

#include "base/json/json.h"

namespace mcp {
	void server_tools ( base::json& result );

	void server_call ( const base::json& params, base::json& result );

	bool server_refuse ( const char* line, int32_t size, const char* why, base::writer& reply );

	bool server_handle ( const char* line, int32_t size, base::writer& reply );

	int32_t server_run ( );
}