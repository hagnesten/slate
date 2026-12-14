#pragma once

#include "base/json/json.h"
#include "base/writer/writer.h"
#include "comp/footage/footage.h"

namespace actions {
	comp::footage* shot_movie ( const base::json& args, double& sensitivity, base::writer& error );

	bool footage_scenes ( const base::json& args, base::json& result, base::writer& error );

	bool footage_span ( const base::json& args, base::json& result, base::writer& error );

	bool layer_cuts ( const base::json& args, base::json& result, base::writer& error );

	void shot_actions_add ( );
}