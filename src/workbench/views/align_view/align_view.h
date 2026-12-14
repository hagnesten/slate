#pragma once

#include "draw/surface/surface.h"

namespace workbench {
	void align_buttons ( draw::rect& area, const char* const* labels, const char* const* values, int32_t count, const char* action, const char* key, bool usable, uint64_t id );

	void align_view ( draw::rect area );
}