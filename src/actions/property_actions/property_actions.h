#pragma once

#include "comp/project/project.h"

namespace actions {
	comp::property* args_property ( const base::json& args, base::writer& error, comp::composition*& in );

	bool args_fill ( const comp::property& on, const base::json& args, float* out, base::writer& error );

	bool property_list ( const base::json& args, base::json& result, base::writer& error );

	bool property_get ( const base::json& args, base::json& result, base::writer& error );

	bool property_set ( const base::json& args, base::json& result, base::writer& error );

	bool key_add ( const base::json& args, base::json& result, base::writer& error );

	bool key_remove ( const base::json& args, base::json& result, base::writer& error );

	bool key_list ( const base::json& args, base::json& result, base::writer& error );

	bool key_clear ( const base::json& args, base::json& result, base::writer& error );

	bool expression_words ( const base::json& args, base::json& result, base::writer& error, bool clear );

	bool expression_set ( const base::json& args, base::json& result, base::writer& error );

	bool expression_errors ( const base::json& args, base::json& result, base::writer& error );

	bool expression_clear ( const base::json& args, base::json& result, base::writer& error );

	bool expression_list ( const base::json& args, base::json& result, base::writer& error );

	bool expression_eval ( const base::json& args, base::json& result, base::writer& error );

	void property_actions_add ( );
}