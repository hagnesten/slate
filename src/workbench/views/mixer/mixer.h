#pragma once

#include "draw/surface/surface.h"

namespace workbench {
	void mixer_meter ( draw::rect bar, float level );

	void mixer_view ( draw::rect area );
}