#pragma once

#include "base/json/json.h"

namespace actions {
	bool layer_handle ( const base::json& args, base::json& result, base::writer& error );

	bool layer_handle_at ( const base::json& args, base::json& result, base::writer& error );

	void handle_actions_add ( );
}