#pragma once

#include "studio/script_ui/script_ui.h"

namespace studio {
	bool script_ui_window_arg ( const base::json& args, script_ui_window& out, base::writer& error );

	bool script_ui_control_arg ( const base::json& args, const script_ui_window& window, int32_t& out, base::writer& error );

	void script_ui_report ( base::json& result );

	bool scriptui_list_action ( const base::json& args, base::json& result, base::writer& error );

	bool scriptui_press_action ( const base::json& args, base::json& result, base::writer& error );

	bool scriptui_set_action ( const base::json& args, base::json& result, base::writer& error );

	bool scriptui_close_action ( const base::json& args, base::json& result, base::writer& error );

	bool scriptui_panel_action ( const base::json& args, base::json& result, base::writer& error );

	bool scriptui_view_action ( const base::json& args, base::json& result, base::writer& error );

	void script_ui_actions_add ( );
}