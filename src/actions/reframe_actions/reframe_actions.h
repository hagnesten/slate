#pragma once

#include "comp/project/project.h"

namespace actions {
	void reframe_focus ( const draw::canvas& frame, const base::list < float >& before, base::list < float >& light, float& x, float& y );

	bool reframe_auto ( const base::json& args, base::json& result, base::writer& error );

	void reframe_actions_add ( );
}