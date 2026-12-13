#pragma once

#include "comp/project/project.h"

namespace actions {
	bool plane_inside ( const float* corners, float x, float y );

	bool track_plane ( const base::json& args, base::json& result, base::writer& error );

	bool frame_motion ( const base::list < float >& before, const base::list < float >& after, int32_t width, int32_t height, double* h );

	bool stabilize_warp ( const base::json& args, base::json& result, base::writer& error );

	void plane_actions_add ( );
}