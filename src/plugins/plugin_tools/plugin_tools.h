#pragma once

#include "plugins/plugin_host/plugin_host.h"
#include "base/json/json.h"

namespace plugins {
	struct tool_entry {
		int32_t plugin = -1;
		int32_t part = -1;
		const char* name = "";
		const char* title = "";
		const char* about = "";
		base::text script;
		bool missing = false;
	};

	struct tool_state {
		base::list < tool_entry > entries;
		int32_t active = -1;
		bool holding = false;
		slate_tool_event last;
	};

	struct tool_job {
		const slate_tool* tool = nullptr;
		const slate_tool_event* event = nullptr;
		int answer = 0;
	};

	extern tool_state tools_now;

	void tool_add_native ( int32_t plugin, int32_t part );

	void tool_add_script ( int32_t plugin, const base::json& entry );

	void tool_forget_script ( int32_t plugin );

	int32_t tool_count ( int32_t plugin );

	int32_t tool_find ( const char* name );

	bool tool_usable ( int32_t index );

	void tool_job_call ( void* user );

	bool tool_script_run ( const tool_entry& entry, const slate_tool_event& event, base::writer& answer );

	bool tool_step ( int32_t index, const slate_tool_event& event, base::writer& answer );
}