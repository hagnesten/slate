#pragma once

#include "comp/project/project.h"

namespace actions {
	bool fill_remove ( const base::json& args, base::json& result, base::writer& error );

	bool fill_list ( const base::json& args, base::json& result, base::writer& error );

	bool fill_clear ( const base::json& args, base::json& result, base::writer& error );

	void fill_actions_add ( );
}