#pragma once

#include "base/json/json.h"

namespace actions {
	bool comp_create ( const base::json& args, base::json& result, base::writer& error );

	bool comp_list ( const base::json& args, base::json& result, base::writer& error );

	bool comp_remove ( const base::json& args, base::json& result, base::writer& error );

	bool comp_set ( const base::json& args, base::json& result, base::writer& error );

	bool comp_open ( const base::json& args, base::json& result, base::writer& error );

	bool comp_step ( const base::json& args, base::json& result, base::writer& error );

	bool comp_time ( const base::json& args, base::json& result, base::writer& error );

	void comp_actions_add ( );
}