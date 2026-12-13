#pragma once

#include "comp/project/project.h"

namespace actions {
	void solve_corners ( const base::list < float >& light, int32_t width, int32_t height, int32_t margin, int32_t wanted, float spacing, base::list < float >& out );

	bool camera_track ( const base::json& args, base::json& result, base::writer& error );

	void solve_actions_add ( );
}