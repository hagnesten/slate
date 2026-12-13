#pragma once

#include "comp/composition/composition.h"
#include "base/json/json.h"

namespace actions {
	comp::bus* bus_find ( comp::composition& in, const char* key );

	void bus_describe ( const comp::composition& in, const comp::bus& from, base::json& out );

	bool bus_levels ( const base::json& args, comp::bus& into, base::writer& error );

	bool audio_bus_add ( const base::json& args, base::json& result, base::writer& error );

	bool audio_bus_set ( const base::json& args, base::json& result, base::writer& error );

	bool audio_bus_remove ( const base::json& args, base::json& result, base::writer& error );

	bool audio_bus_route ( const base::json& args, base::json& result, base::writer& error );

	bool audio_master ( const base::json& args, base::json& result, base::writer& error );

	bool audio_buses ( const base::json& args, base::json& result, base::writer& error );

	void bus_actions_add ( );
}