#pragma once

#include "base/json/json.h"
#include "base/writer/writer.h"
#include "plugins/plugin_host/plugin_host.h"

namespace proof {
	const char* command_ending ( );

	void command_library ( const char* folder, const char* name, base::writer& out );

	bool command_call ( const char* action, const char* arguments, base::json& result, base::writer& error );

	const plugins::plugin_record* command_skipped ( const char* name );

	bool command_said ( const base::json& result, const char* words );

	bool plugin_commands_run_unload_and_reload ( );
}