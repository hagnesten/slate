#pragma once

#include "draw/surface/surface.h"
#include "comp/composition/composition.h"

namespace workbench {
	void character_set ( const comp::layer& on, const char* key, const char* text, bool flag, bool as_flag );

	void character_view ( draw::rect area );
}