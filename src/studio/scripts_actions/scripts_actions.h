#pragma once

#include "base/json/json.h"
#include "base/writer/writer.h"

namespace studio {
	bool scripts_language_arg ( const base::json& args, int32_t& out, base::writer& error );

	void scripts_report ( base::json& result );

	bool scripts_set ( const base::json& args, base::json& result, base::writer& error );

	bool scripts_run_action ( const base::json& args, base::json& result, base::writer& error );

	bool scripts_open_action ( const base::json& args, base::json& result, base::writer& error );

	bool scripts_save_action ( const base::json& args, base::json& result, base::writer& error );

	void scripts_debug_report ( base::json& result );

	bool scripts_debug_action ( const base::json& args, base::json& result, base::writer& error );

	bool scripts_step_action ( const base::json& args, base::json& result, base::writer& error );

	bool scripts_break_action ( const base::json& args, base::json& result, base::writer& error );

	bool scripts_console_action ( const base::json& args, base::json& result, base::writer& error );

	bool scripts_debug_stop_action ( const base::json& args, base::json& result, base::writer& error );

	void scripts_actions_add ( );
}