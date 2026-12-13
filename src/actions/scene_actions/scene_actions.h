#pragma once

#include "comp/composition/composition.h"
#include "base/json/json.h"

namespace actions {
	void scene_value ( const comp::composition& in, comp::layer& on, const char* name, int32_t size, const float* values );

	bool scene_number ( const base::json& args, const char* key, double low, double high, comp::composition& in, comp::layer& on, const char* name, base::writer& error );

	comp::layer* scene_find ( comp::composition& in, const base::json& args, comp::layer_kind kind, base::writer& error );

	bool layer_material ( const base::json& args, base::json& result, base::writer& error );

	bool light_set ( const base::json& args, base::json& result, base::writer& error );

	bool camera_focus ( const base::json& args, base::json& result, base::writer& error );

	void scene_actions_add ( );
}