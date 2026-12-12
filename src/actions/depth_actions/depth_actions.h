#pragma once

#include "base/json/json.h"

namespace actions {
	bool layer_3d ( const base::json& args, base::json& result, base::writer& error );

	bool layer_add_camera ( const base::json& args, base::json& result, base::writer& error );

	bool layer_add_light ( const base::json& args, base::json& result, base::writer& error );

	void depth_actions_add ( );
}