#pragma once

#include "base/json/json.h"
#include "comp/project/project.h"

namespace actions {
	comp::effect_preset* preset_find ( const char* name );

	void preset_describe ( const comp::effect_preset& from, base::json& out );

	bool preset_save ( const base::json& args, base::json& result, base::writer& error );

	bool preset_apply ( const base::json& args, base::json& result, base::writer& error );

	bool preset_list ( const base::json& args, base::json& result, base::writer& error );

	bool preset_remove ( const base::json& args, base::json& result, base::writer& error );

	bool preset_export ( const base::json& args, base::json& result, base::writer& error );

	bool preset_import ( const base::json& args, base::json& result, base::writer& error );

	void preset_actions_add ( );
}