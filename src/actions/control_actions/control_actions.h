#pragma once

#include "comp/project/project.h"

namespace actions {
	comp::exposed* control_find ( comp::composition& in, const char* label );

	void control_describe ( const comp::composition& in, const comp::exposed& which, base::json& out );

	bool control_add ( comp::composition& in, const char* label, uint64_t layer, const char* property );

	void control_template ( comp::composition& in, const char* title, const char* subtitle, const char* accent, const char* backdrop );

	bool control_effect_color ( comp::composition& in, const comp::layer& on, const float* wanted, const char* label );

	void control_fallback ( comp::composition& in );

	bool comp_expose ( const base::json& args, base::json& result, base::writer& error );

	bool comp_unexpose ( const base::json& args, base::json& result, base::writer& error );

	bool comp_controls ( const base::json& args, base::json& result, base::writer& error );

	bool comp_control_set ( const base::json& args, base::json& result, base::writer& error );

	void control_actions_add ( );
}