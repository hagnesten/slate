#pragma once

#include "base/json/json.h"

namespace actions {
	bool render_frame ( const base::json& args, base::json& result, base::writer& error );

	bool render_pixel ( const base::json& args, base::json& result, base::writer& error );

	void render_actions_add ( );
}