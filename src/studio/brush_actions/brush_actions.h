#pragma once

#include "base/json/json.h"

namespace studio {
	bool paint_settings ( const base::json& args, base::json& result, base::writer& error );

	void brush_actions_add ( );
}