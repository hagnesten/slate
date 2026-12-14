#pragma once

#include "plugins/plugin_host/plugin_host.h"
#include "actions/registry/registry.h"
#include "base/json/json.h"

namespace plugins {
	struct menu_entry {
		int32_t plugin = -1;
		const char* name = "";
		const char* menu = "";
		const char* action = "";
		base::json arguments;
		bool missing = false;
	};

	struct menu_item_state {
		base::list < menu_entry > entries;
	};

	extern menu_item_state menu_items_now;

	const char* menu_place ( const char* menu );

	actions::action* menu_action ( const char* name );

	bool menu_add ( int32_t plugin, const char* name, const char* menu, const char* group, const char* title, const char* action, const base::json& arguments, base::writer& problem );

	bool menu_add_native ( int32_t plugin, int32_t part, base::writer& problem );

	void menu_forget_script ( int32_t plugin );

	int32_t menu_count ( int32_t plugin );

	bool menu_run ( const base::json& args, base::json& result, base::writer& error );
}