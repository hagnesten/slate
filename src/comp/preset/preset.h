#pragma once

#include "comp/effect/effect.h"
#include "base/json/json.h"

namespace comp {
	struct effect_preset {
		base::text name;
		base::text about;
		base::list < effect > effects;
	};

	void preset_write ( const effect_preset& from, base::json& out );

	bool preset_read ( const base::json& from, effect_preset& out );

	void preset_shift ( effect_preset& which, double by );
}