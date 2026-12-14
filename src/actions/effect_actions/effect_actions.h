#pragma once

#include "comp/project/project.h"

namespace actions {
	extern base::list < base::text > effect_names;

	comp::effect* args_effect ( comp::layer& on, const base::json& args, base::writer& error );

	bool effect_fill ( comp::effect& into, const fx::kind& known, const base::json& args, double time, base::writer& error );

	void describe_effect ( const comp::effect& from, int32_t index, double time, base::json& out );

	bool effect_put ( const fx::kind& known, const base::json& args, base::json& result, base::writer& error );

	bool effect_add ( const base::json& args, base::json& result, base::writer& error );

	bool effect_add_named ( const base::json& args, base::json& result, base::writer& error );

	bool effect_set ( const base::json& args, base::json& result, base::writer& error );

	bool effect_remove ( const base::json& args, base::json& result, base::writer& error );

	bool effect_reset ( const base::json& args, base::json& result, base::writer& error );

	bool effect_move ( const base::json& args, base::json& result, base::writer& error );

	bool effect_list ( const base::json& args, base::json& result, base::writer& error );

	bool effect_kinds ( const base::json& args, base::json& result, base::writer& error );

	void effect_actions_add ( );
}