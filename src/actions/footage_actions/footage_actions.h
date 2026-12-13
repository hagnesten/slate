#pragma once

#include "comp/project/project.h"

namespace actions {
	bool footage_import ( const base::json& args, base::json& result, base::writer& error );

	bool footage_browse ( const base::json& args, base::json& result, base::writer& error );

	void describe_footage ( const comp::footage& from, base::json& out );

	bool footage_list ( const base::json& args, base::json& result, base::writer& error );

	bool layer_add_footage ( const base::json& args, base::json& result, base::writer& error );

	bool layer_add_comp ( const base::json& args, base::json& result, base::writer& error );

	bool layer_add_path ( const base::json& args, base::json& result, base::writer& error );

	bool draw_stroke ( const base::json& args, base::json& result, base::writer& error );

	bool footage_reload ( const base::json& args, base::json& result, base::writer& error );

	void footage_actions_add ( );
}