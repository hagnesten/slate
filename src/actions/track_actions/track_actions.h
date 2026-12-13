#pragma once

#include "comp/project/project.h"
#include "draw/canvas/canvas.h"

namespace actions {
	void track_light ( const draw::canvas& frame, base::list < float >& out );

	float track_match ( const base::list < float >& before, const base::list < float >& after, int32_t width, int32_t height, float from_x, float from_y, int32_t reach, int32_t search, float& to_x, float& to_y );

	float track_match_near ( const base::list < float >& before, const base::list < float >& after, int32_t width, int32_t height, float from_x, float from_y, float guess_x, float guess_y, int32_t reach, int32_t search, float& to_x, float& to_y );

	bool track_point ( const base::json& args, base::json& result, base::writer& error );

	bool track_stabilize ( const base::json& args, base::json& result, base::writer& error );

	bool track_attach ( const base::json& args, base::json& result, base::writer& error );

	void track_actions_add ( );
}