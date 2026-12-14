#pragma once

#include "base/json/json.h"
#include "actions/registry/registry.h"

namespace studio {
	actions::action* shortcut_action ( const char* name );

	bool shortcut_change ( actions::action& which, const char* keys, bool replace, base::json& result, base::writer& error );

	bool shortcut_set ( const base::json& args, base::json& result, base::writer& error );

	bool shortcut_reset ( const base::json& args, base::json& result, base::writer& error );

	bool shortcut_list ( const base::json& args, base::json& result, base::writer& error );

	void shortcut_actions_add ( );
}