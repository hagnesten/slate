#pragma once

#include "base/json/json.h"
#include "base/writer/writer.h"

namespace actions {
	bool run_script ( const base::json& args, base::json& result, base::writer& error );

	bool file_read_text ( const base::json& args, base::json& result, base::writer& error );

	void script_actions_add ( );
}