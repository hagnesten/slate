#pragma once

#include "base/json/json.h"
#include "templates/custom/custom.h"

namespace actions {
	bool template_list ( const base::json& args, base::json& result, base::writer& error );

	bool template_apply_own ( const templates::custom& from, const base::json& args, base::json& result, base::writer& error );

	bool template_save ( const base::json& args, base::json& result, base::writer& error );

	bool template_remove ( const base::json& args, base::json& result, base::writer& error );

	bool template_apply ( const base::json& args, base::json& result, base::writer& error );

	void template_actions_add ( );
}