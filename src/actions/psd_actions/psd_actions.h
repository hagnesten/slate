#pragma once

#include "base/json/json.h"

namespace actions {
	bool psd_import ( const base::json& args, base::json& result, base::writer& error );

	void psd_actions_add ( );
}