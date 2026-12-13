#pragma once

#include "comp/project/project.h"

namespace actions {
	void join_fade ( comp::composition& in, comp::layer& on, double from, double to, bool rising );

	bool transition_join ( const base::json& args, base::json& result, base::writer& error );

	void join_actions_add ( );
}