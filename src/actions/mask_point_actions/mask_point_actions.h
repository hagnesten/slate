#pragma once

#include "base/json/json.h"
#include "comp/project/project.h"
#include "comp/bezier/bezier.h"

namespace actions {
	void describe_points ( const comp::bezier& path, base::json& out );

	comp::mask* mask_open_pen ( comp::layer& on );

	bool mask_point_move ( const base::json& args, base::json& result, base::writer& error );

	bool mask_point_add ( const base::json& args, base::json& result, base::writer& error );

	bool mask_point_remove ( const base::json& args, base::json& result, base::writer& error );

	bool mask_pen ( const base::json& args, base::json& result, base::writer& error );

	void mask_point_actions_add ( );
}