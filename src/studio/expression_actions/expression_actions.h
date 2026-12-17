#pragma once

#include "base/json/json.h"
#include "base/writer/writer.h"

namespace studio {
	bool expression_language_list ( const base::json& args, base::json& result, base::writer& error );

	bool expression_editor_open ( const base::json& args, base::writer& error );

	bool expression_insert ( const base::json& args, base::json& result, base::writer& error );

	bool expression_language_menu ( const base::json& args, base::json& result, base::writer& error );

	bool expression_error_show ( const base::json& args, base::json& result, base::writer& error );

	void expression_actions_add ( );
}