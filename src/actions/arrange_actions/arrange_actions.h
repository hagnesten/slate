#pragma once

#include "comp/project/project.h"

namespace actions {
	void arrange_shift_keys ( comp::layer& on, double by );

	void arrange_unique ( const char* wanted, base::writer& out );

	bool layer_split ( const base::json& args, base::json& result, base::writer& error );

	bool layer_trim ( const base::json& args, base::json& result, base::writer& error );

	bool layer_slide ( const base::json& args, base::json& result, base::writer& error );

	bool layer_center ( const base::json& args, base::json& result, base::writer& error );

	bool layer_fit ( const base::json& args, base::json& result, base::writer& error );

	bool layer_precompose ( const base::json& args, base::json& result, base::writer& error );

	bool layer_sequence ( const base::json& args, base::json& result, base::writer& error );

	bool comp_duplicate ( const base::json& args, base::json& result, base::writer& error );

	bool key_shift ( const base::json& args, base::json& result, base::writer& error );

	bool key_scale ( const base::json& args, base::json& result, base::writer& error );

	bool key_reverse ( const base::json& args, base::json& result, base::writer& error );

	bool key_ease ( const base::json& args, base::json& result, base::writer& error );

	bool shape_repeat ( const base::json& args, base::json& result, base::writer& error );

	bool shape_trim ( const base::json& args, base::json& result, base::writer& error );

	void arrange_actions_add ( );
}