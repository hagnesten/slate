#pragma once

#include "base/json/json.h"
#include "base/writer/writer.h"

namespace actions {
	void sketch_point ( base::writer& out, float x, float y );

	bool draw_shape ( const base::json& args, base::json& result, base::writer& error );

	bool draw_erase ( const base::json& args, base::json& result, base::writer& error );

	bool draw_clear ( const base::json& args, base::json& result, base::writer& error );

	void sketch_actions_add ( );
}