#pragma once

#include "base/list/list.h"

namespace draw {
	struct color {
		float r = 0.0f;
		float g = 0.0f;
		float b = 0.0f;
		float a = 1.0f;
	};

	struct rect {
		float x = 0.0f;
		float y = 0.0f;
		float w = 0.0f;
		float h = 0.0f;
	};

	struct surface {
		int32_t width = 0;
		int32_t height = 0;
		base::list < uint32_t > pixels;
		rect clip;
	};

	color from_hex ( uint32_t rgb, float alpha = 1.0f );

	uint32_t pack ( color value );

	rect inset ( rect area, float by );

	rect overlap ( rect a, rect b );

	bool inside ( rect area, float x, float y );

	void surface_size ( surface& target, int32_t width, int32_t height );

	void surface_size_raw ( surface& target, int32_t width, int32_t height );

	void clear ( surface& target, color value );

	void blend ( surface& target, int32_t x, int32_t y, color value, float cover );

	void fill_span ( surface& target, int32_t y, int32_t from, int32_t to, color value );

	void fill ( surface& target, rect area, color value );

	void fill_round ( surface& target, rect area, float radius, color value );

	void outline_round ( surface& target, rect area, float radius, float width, color value );

	float round_cover ( rect area, float radius, float px, float py );
}