#pragma once

#include "comp/property/property.h"
#include "fx/catalog/catalog.h"

namespace comp {
	struct effect {
		base::text kind;
		bool on = true;
		base::list < property > properties;
	};

	effect effect_make ( const fx::kind& from );

	property* effect_property ( effect& in, const char* name );

	void effect_apply ( const effect& which, double time, uint32_t seed, draw::canvas& picture, const fx::context& start = fx::context ( ), float scale = 1.0f );

	void effect_run ( const effect& which, double time, uint32_t seed, draw::canvas& picture, const fx::context& start, float scale );

	void effect_write ( const effect& from, base::json& out );

	bool effect_read ( const base::json& from, effect& out );
}