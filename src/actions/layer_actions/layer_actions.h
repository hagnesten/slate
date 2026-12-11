#pragma once

#include "comp/project/project.h"

namespace actions {
	bool layer_add_solid ( const base::json& args, base::json& result, base::writer& error );

	bool layer_add_null ( const base::json& args, base::json& result, base::writer& error );

	comp::layer& layer_put_top ( comp::composition& in, comp::layer& made );

	bool layer_add_shape ( const base::json& args, base::json& result, base::writer& error );

	bool layer_add_text ( const base::json& args, base::json& result, base::writer& error );

	bool blend_list ( const base::json& args, base::json& result, base::writer& error );

	bool layer_add_adjustment ( const base::json& args, base::json& result, base::writer& error );

	bool layer_list ( const base::json& args, base::json& result, base::writer& error );

	bool layer_remove ( const base::json& args, base::json& result, base::writer& error );

	bool layer_duplicate ( const base::json& args, base::json& result, base::writer& error );

	bool layer_move ( const base::json& args, base::json& result, base::writer& error );

	bool layer_set ( const base::json& args, base::json& result, base::writer& error );

	bool layer_select ( const base::json& args, base::json& result, base::writer& error );

	void layer_actions_add ( );
}