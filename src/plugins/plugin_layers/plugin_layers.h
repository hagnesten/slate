#pragma once

#include "plugins/plugin_host/plugin_host.h"
#include "base/json/json.h"

namespace plugins {
	struct layer_type_entry {
		int32_t plugin = -1;
		const char* name = "";
		const char* action = "";
		const char* title = "";
		const char* effect = "";
		base::json settings;
		bool missing = false;
	};

	struct layer_type_state {
		base::list < layer_type_entry > entries;
	};

	extern layer_type_state layer_types_now;

	bool layer_type_add ( int32_t plugin, const char* name, const char* title, const char* about, const char* effect, const base::json& settings, base::writer& problem );

	void layer_type_forget_script ( int32_t plugin );

	int32_t layer_type_count ( int32_t plugin );

	bool layer_type_run ( const base::json& args, base::json& result, base::writer& error );
}