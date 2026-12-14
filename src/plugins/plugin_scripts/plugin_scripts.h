#pragma once

#include "plugins/plugin_host/plugin_host.h"
#include "base/json/json.h"

namespace plugins {
	struct script_action {
		int32_t plugin = -1;
		const char* name = "";
		const char* title = "";
		const char* about = "";
		base::text script;
		bool changes = true;
		bool missing = false;
	};

	struct script_state {
		base::list < script_action > actions;
		double checked = 0.0;
		int32_t reloads = 0;
	};

	extern script_state scripts_now;

	bool script_folder ( const char* path );

	bool script_manifest_read ( const char* folder, base::json& out, base::writer& problem );

	bool script_action_apply ( int32_t plugin, const base::json& entry, base::writer& problem );

	void script_panels_apply ( int32_t plugin, const base::json& manifest );

	bool script_plugin_load ( const char* folder, base::writer& problem );

	bool script_action_run ( const base::json& args, base::json& result, base::writer& error );

	int32_t script_reload ( );

	void script_tick ( );
}