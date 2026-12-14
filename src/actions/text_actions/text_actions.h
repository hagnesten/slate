#pragma once

#include "comp/project/project.h"

namespace actions {
	comp::property& text_property ( comp::layer& on, const char* name, int32_t size, float first, float second );

	comp::property& text_keep ( comp::layer& on, const char* name, int32_t size, const float* start );

	bool text_animate ( const base::json& args, base::json& result, base::writer& error );

	bool text_range ( const base::json& args, base::json& result, base::writer& error );

	bool text_box ( const base::json& args, base::json& result, base::writer& error );

	bool text_paragraph ( const base::json& args, base::json& result, base::writer& error );

	void text_actions_add ( );
}