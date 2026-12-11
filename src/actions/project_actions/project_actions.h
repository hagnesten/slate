#pragma once

#include "base/json/json.h"

namespace actions {
	bool project_new ( const base::json& args, base::json& result, base::writer& error );

	bool project_save ( const base::json& args, base::json& result, base::writer& error );

	bool project_open ( const base::json& args, base::json& result, base::writer& error );

	bool project_info ( const base::json& args, base::json& result, base::writer& error );

	bool edit_undo ( const base::json& args, base::json& result, base::writer& error );

	bool edit_redo ( const base::json& args, base::json& result, base::writer& error );

	bool edit_history ( const base::json& args, base::json& result, base::writer& error );

	bool action_list ( const base::json& args, base::json& result, base::writer& error );

	void project_actions_add ( );
}