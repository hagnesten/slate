#pragma once

#include "base/json/json.h"
#include "studio/workspaces/workspaces.h"

namespace studio {
	bool panel_workspace ( const base::json& args, workspace& out, base::writer& error );

	void panel_report ( workspace which, base::json& result );

	bool panel_place ( const base::json& args, base::json& result, base::writer& error );

	bool panel_size ( const base::json& args, base::json& result, base::writer& error );

	bool panel_reset ( const base::json& args, base::json& result, base::writer& error );

	bool panel_layout ( const base::json& args, base::json& result, base::writer& error );

	void panel_actions_add ( );
}