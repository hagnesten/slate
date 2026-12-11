#include "studio/layout/layout.h"
#include "base/math/math.h"

draw::rect studio::cut_top ( draw::rect& area, float height ) {
	height = base::clamp ( height, 0.0f, area.h );

	draw::rect made { area.x, area.y, area.w, height };

	area.y += height;
	area.h -= height;

	return made;
}

draw::rect studio::cut_bottom ( draw::rect& area, float height ) {
	height = base::clamp ( height, 0.0f, area.h );
	area.h -= height;

	return draw::rect { area.x, area.y + area.h, area.w, height };
}

draw::rect studio::cut_left ( draw::rect& area, float width ) {
	width = base::clamp ( width, 0.0f, area.w );

	draw::rect made { area.x, area.y, width, area.h };

	area.x += width;
	area.w -= width;

	return made;
}

draw::rect studio::cut_right ( draw::rect& area, float width ) {
	width = base::clamp ( width, 0.0f, area.w );
	area.w -= width;

	return draw::rect { area.x + area.w, area.y, width, area.h };
}

draw::rect studio::center_in ( draw::rect area, float width, float height ) {
	return snap ( draw::rect { area.x + ( area.w - width ) * 0.5f, area.y + ( area.h - height ) * 0.5f, width, height } );
}

draw::rect studio::snap ( draw::rect area ) {
	float right = base::round ( area.x + area.w );
	float bottom = base::round ( area.y + area.h );

	area.x = base::round ( area.x );
	area.y = base::round ( area.y );
	area.w = right - area.x;
	area.h = bottom - area.y;

	return area;
}

float studio::middle_of ( draw::rect area ) {
	return area.y + area.h * 0.5f;
}