#pragma once

#include "comp/project/project.h"

namespace actions {
	bool multicam_offset ( const base::json& args, base::json& result, base::writer& error );

	bool multicam_create ( const base::json& args, base::json& result, base::writer& error );

	bool multicam_switch ( const base::json& args, base::json& result, base::writer& error );

	bool multicam_angle ( const base::json& args, base::json& result, base::writer& error );

	void multicam_actions_add ( );
}