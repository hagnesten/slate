#pragma once

#include "base/json/json.h"
#include "base/writer/writer.h"

namespace studio {
	struct script_folders_state {
		base::text root;
		bool open = false;
		base::list < base::text > menu;
		base::list < base::text > startup;
		base::list < base::text > panels;
		int32_t ran = 0;
		int32_t failed = 0;
		base::writer log;
	};

	extern script_folders_state script_folders_now;

	void script_folders_default ( base::writer& out );

	bool script_folders_before ( const char* a, const char* b );

	bool script_folders_list ( const char* folder, base::list < base::text >& names );

	void script_folders_open ( const char* root );

	bool script_folders_run ( const char* path, base::writer& log );

	int32_t script_folders_startup ( );

	void script_folders_report ( base::json& result );

	bool scripts_startup_action ( const base::json& args, base::json& result, base::writer& error );

	bool scripts_folder_action ( const base::json& args, base::json& result, base::writer& error );

	bool scripts_menu_run_action ( const base::json& args, base::json& result, base::writer& error );

	bool scripts_run_file_action ( const base::json& args, base::json& result, base::writer& error );

	void script_folders_actions_add ( );
}