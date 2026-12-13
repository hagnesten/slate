#pragma once

#include "comp/project/project.h"

namespace actions {
	int32_t puppet_find ( const comp::layer& on, const base::json& args );

	bool puppet_pin ( const base::json& args, base::json& result, base::writer& error );

	bool puppet_move ( const base::json& args, base::json& result, base::writer& error );

	bool puppet_list ( const base::json& args, base::json& result, base::writer& error );

	bool puppet_remove ( const base::json& args, base::json& result, base::writer& error );

	bool puppet_clear ( const base::json& args, base::json& result, base::writer& error );

	void puppet_actions_add ( );
}