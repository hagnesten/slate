#pragma once

#include "draw/surface/surface.h"

namespace studio {
	draw::rect cut_top ( draw::rect& area, float height );

	draw::rect cut_bottom ( draw::rect& area, float height );

	draw::rect cut_left ( draw::rect& area, float width );

	draw::rect cut_right ( draw::rect& area, float width );

	draw::rect center_in ( draw::rect area, float width, float height );

	draw::rect snap ( draw::rect area );

	float middle_of ( draw::rect area );
}