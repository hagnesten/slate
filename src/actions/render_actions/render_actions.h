#pragma once

#include "base/json/json.h"

namespace actions {
	bool render_device ( const base::json& args, base::json& result, base::writer& error );

	bool render_frame ( const base::json& args, base::json& result, base::writer& error );

	bool render_pixel ( const base::json& args, base::json& result, base::writer& error );

	bool render_add ( const base::json& args, base::json& result, base::writer& error );

	bool render_preset ( const base::json& args, base::json& result, base::writer& error );

	bool render_list ( const base::json& args, base::json& result, base::writer& error );

	bool render_remove ( const base::json& args, base::json& result, base::writer& error );

	bool render_start ( const base::json& args, base::json& result, base::writer& error );

	void render_actions_add ( );
}