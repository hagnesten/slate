#pragma once

#include "base/json/json.h"

namespace actions {
	bool lut_apply ( const base::json& args, base::json& result, base::writer& error );

	bool transition_add ( const base::json& args, base::json& result, base::writer& error );

	bool lut_export ( const base::json& args, base::json& result, base::writer& error );

	void look_actions_add ( );
}