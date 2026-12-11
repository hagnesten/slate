#pragma once

#include "draw/surface/surface.h"

namespace workbench {
	draw::rect viewer_fit ( draw::rect area, float width, float height, float margin );

	void viewer_transport ( draw::rect bar );

	void viewer_view ( draw::rect area );
}