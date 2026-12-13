#pragma once

#include "comp/project/project.h"

namespace actions {
	bool font_list ( const base::json& args, base::json& result, base::writer& error );

	bool font_add ( const base::json& args, base::json& result, base::writer& error );

	bool text_font ( const base::json& args, base::json& result, base::writer& error );

	void font_actions_add ( );
}