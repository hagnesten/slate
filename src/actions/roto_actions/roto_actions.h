#pragma once

#include "comp/project/project.h"

namespace actions {
	bool roto_points ( const comp::composition& in, const comp::layer& on, double time, const char* text, base::list < float >& out );

	bool roto_brush ( const base::json& args, base::json& result, base::writer& error );

	bool roto_refine ( const base::json& args, base::json& result, base::writer& error );

	bool roto_clear ( const base::json& args, base::json& result, base::writer& error );

	void roto_actions_add ( );
}