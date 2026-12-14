#pragma once

#include "base/json/json.h"

namespace studio {
	bool info_read_action ( const base::json& args, base::json& result, base::writer& error );

	void info_actions_add ( );
}