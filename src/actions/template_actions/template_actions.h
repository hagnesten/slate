#pragma once

#include "base/json/json.h"

namespace actions {
	bool template_list ( const base::json& args, base::json& result, base::writer& error );

	bool template_apply ( const base::json& args, base::json& result, base::writer& error );

	void template_actions_add ( );
}