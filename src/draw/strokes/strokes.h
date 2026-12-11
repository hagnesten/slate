#pragma once

#include "draw/surface/surface.h"

namespace draw {
	float segment_distance ( float px, float py, float x0, float y0, float x1, float y1 );

	void line ( surface& target, float x0, float y0, float x1, float y1, float width, color value );

	void triangle ( surface& target, float x0, float y0, float x1, float y1, float x2, float y2, color value );

	void dot ( surface& target, float x, float y, float radius, color value );

	void ring ( surface& target, float x, float y, float radius, float width, color value );
}