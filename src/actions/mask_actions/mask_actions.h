#pragma once

#include "comp/project/project.h"

namespace actions {
	comp::mask* args_mask ( comp::layer& on, const base::json& args, base::writer& error );

	void describe_mask ( const comp::mask& from, int32_t index, double time, base::json& out );

	bool mask_add ( const base::json& args, base::json& result, base::writer& error );

	bool mask_set ( const base::json& args, base::json& result, base::writer& error );

	bool mask_path_key ( const base::json& args, base::json& result, base::writer& error );

	bool mask_feather_points ( const base::json& args, base::json& result, base::writer& error );

	bool mask_remove ( const base::json& args, base::json& result, base::writer& error );

	bool mask_list ( const base::json& args, base::json& result, base::writer& error );

	void mask_actions_add ( );
}