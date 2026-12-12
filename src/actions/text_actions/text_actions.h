#pragma once

#include "comp/project/project.h"

namespace actions {
	comp::property& text_property ( comp::layer& on, const char* name, int32_t size, float first, float second );

	bool text_animate ( const base::json& args, base::json& result, base::writer& error );

	void text_actions_add ( );
}