#pragma once

#include "comp/project/project.h"

namespace actions {
	void describe_stroke ( const comp::stroke& from, int32_t index, base::json& out );

	bool paint_stroke ( const base::json& args, base::json& result, base::writer& error );

	bool paint_list ( const base::json& args, base::json& result, base::writer& error );

	bool paint_remove ( const base::json& args, base::json& result, base::writer& error );

	bool paint_clear ( const base::json& args, base::json& result, base::writer& error );

	void paint_actions_add ( );
}