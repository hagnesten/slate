#pragma once

#include "comp/project/project.h"

namespace actions {
	void color_reload ( );

	bool color_spaces ( const base::json& args, base::json& result, base::writer& error );

	bool color_working ( const base::json& args, base::json& result, base::writer& error );

	bool footage_interpret ( const base::json& args, base::json& result, base::writer& error );

	void color_actions_add ( );
}