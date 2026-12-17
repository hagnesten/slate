#pragma once

#include "plugins/plugin_host/plugin_host.h"
#include "base/json/json.h"

namespace plugins {
	struct command_job {
		const slate_descriptor* descriptor = nullptr;
		const char* argument = nullptr;
		int answer = 0;
	};

	const char* const command_menu = "Edit";

	const char* const command_group = "Plugins";

	const char* const command_prefix = "plugin_run_";

	constexpr int32_t command_flag_count = 5;

	const int32_t command_flag_bits [ command_flag_count ] = { SLATE_PLUGIN_UNLOAD, SLATE_PLUGIN_HIDE, SLATE_PLUGIN_STARTUP, SLATE_PLUGIN_FIX, SLATE_PLUGIN_NEEDS_COMP };

	const char* const command_flag_words [ command_flag_count ] = { "unload after run", "hidden from the menu", "loaded at startup", "fixed in memory", "needs a composition" };

	const char* host_option ( const char* name );

	void option_set ( const char* name, const char* value );

	bool option_parse ( const char* given );

	void command_slug ( const char* name, base::writer& out );

	void command_flags ( int32_t flags, base::writer& out );

	bool command_check ( const slate_descriptor* descriptor, const char* plugin, int32_t self, base::writer& problem );

	void command_keep ( int32_t plugin );

	void command_attach ( int32_t plugin );

	void command_init_call ( void* user );

	void command_run_call ( void* user );

	void command_term_call ( void* user );

	bool command_init ( int32_t plugin, int32_t& answer, base::writer& problem );

	void command_term ( int32_t plugin );

	bool command_lazy ( int32_t plugin );

	int32_t command_find ( const char* name );

	bool command_unchanged ( );

	void command_unmark ( bool marked );

	bool command_run ( int32_t plugin, const char* argument, base::json& result, base::writer& error );

	bool command_action_run ( const base::json& args, base::json& result, base::writer& error );

	bool command_run_named ( const base::json& args, base::json& result, base::writer& error );

	bool command_option ( const base::json& args, base::json& result, base::writer& error );

	void command_describe ( const plugin_record& from, base::json& out );
}