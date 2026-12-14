#pragma once

#include "draw/surface/surface.h"
#include "comp/composition/composition.h"

namespace workbench {
	struct character_state {
		float scroll = 0.0f;
		float used = 0.0f;
	};

	extern character_state character_now;

	void character_body ( comp::composition& open, comp::layer& chosen, draw::rect& body );

	void character_set ( const comp::layer& on, const char* key, const char* text, bool flag, bool as_flag );

	void character_paragraph ( const comp::layer& on, const char* key, double value, const char* text );

	void character_view ( draw::rect area );
}