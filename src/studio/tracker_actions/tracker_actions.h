#pragma once

#include "base/json/json.h"

namespace studio {
	bool tracker_set ( const base::json& args, base::json& result, base::writer& error );

	void tracker_actions_add ( );
}