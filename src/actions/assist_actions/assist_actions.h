#pragma once

#include "comp/project/project.h"

namespace actions {
	bool key_smooth ( const base::json& args, base::json& result, base::writer& error );

	bool key_exponential ( const base::json& args, base::json& result, base::writer& error );

	bool motion_sketch ( const base::json& args, base::json& result, base::writer& error );

	bool key_rove ( const base::json& args, base::json& result, base::writer& error );

	bool key_shape ( const base::json& args, base::json& result, base::writer& error );

	void assist_actions_add ( );
}