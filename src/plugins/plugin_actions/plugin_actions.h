#pragma once

#include "plugins/plugin_host/plugin_host.h"
#include "base/json/json.h"

namespace plugins {
	constexpr int32_t plugin_answer_room = 1 << 16;

	struct plugin_run {
		const slate_action* action = nullptr;
		const char* arguments = nullptr;
		char* result = nullptr;
		int room = 0;
		int answer = 0;
	};

	void plugin_run_call ( void* user );

	void plugin_action_add ( int32_t plugin, int32_t part );

	bool plugin_action_run ( const base::json& args, base::json& result, base::writer& error );

	void plugin_describe ( const plugin_record& from, base::json& out );

	bool plugin_list ( const base::json& args, base::json& result, base::writer& error );

	bool plugin_load_action ( const base::json& args, base::json& result, base::writer& error );

	bool plugin_enable ( const base::json& args, base::json& result, base::writer& error );

	bool plugin_reload ( const base::json& args, base::json& result, base::writer& error );

	bool plugin_log ( const base::json& args, base::json& result, base::writer& error );

	bool plugin_panel_press ( const base::json& args, base::json& result, base::writer& error );

	bool plugin_tool_use ( const base::json& args, base::json& result, base::writer& error );

	void plugin_actions_add ( );
}