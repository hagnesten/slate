#pragma once

#include "base/json/json.h"
#include "base/writer/writer.h"

namespace actions {
	bool footage_scenes ( const base::json& args, base::json& result, base::writer& error );

	void shot_actions_add ( );
}