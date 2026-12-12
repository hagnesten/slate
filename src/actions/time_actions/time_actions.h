#pragma once

#include "comp/project/project.h"

namespace actions {
	void describe_time ( const comp::composition& in, const comp::layer& from, base::json& out );

	bool layer_stretch ( const base::json& args, base::json& result, base::writer& error );

	bool layer_reverse ( const base::json& args, base::json& result, base::writer& error );

	bool layer_remap ( const base::json& args, base::json& result, base::writer& error );

	bool layer_freeze ( const base::json& args, base::json& result, base::writer& error );

	void time_actions_add ( );
}