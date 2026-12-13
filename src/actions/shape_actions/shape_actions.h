#pragma once

#include "comp/project/project.h"

namespace actions {
	comp::layer* shape_layer ( const base::json& args, base::writer& error, comp::composition*& in );

	bool shape_part_add ( const base::json& args, base::json& result, base::writer& error );

	bool shape_part_remove ( const base::json& args, base::json& result, base::writer& error );

	bool shape_operator ( const base::json& args, base::json& result, base::writer& error );

	bool shape_path_key ( const base::json& args, base::json& result, base::writer& error );

	void shape_actions_add ( );
}