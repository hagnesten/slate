#pragma once

#include "base/json/json.h"

namespace studio {
	bool view_theme ( const base::json& args, base::json& result, base::writer& error );

	bool view_motion ( const base::json& args, base::json& result, base::writer& error );

	bool view_workspace ( const base::json& args, base::json& result, base::writer& error );

	bool view_finder ( const base::json& args, base::json& result, base::writer& error );

	bool view_state ( const base::json& args, base::json& result, base::writer& error );

	void view_actions_add ( );
}