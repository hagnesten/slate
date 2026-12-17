#pragma once

#include "draw/canvas/canvas.h"

namespace fx {
	constexpr int32_t extent_room = 16;

	struct extent_level {
		bool given = false;
		bool told = false;
		draw::box within;
		draw::box after;
	};

	struct extent_state {
		extent_level levels [ extent_room ];
		int32_t depth = 0;
		bool offered = false;
		draw::box offer;
		bool known = false;
		draw::box last;
	};

	extern extent_state extent_now;

	void extent_offer ( const draw::box& within );

	void extent_enter ( );

	void extent_leave ( );

	const draw::box* extent_within ( );

	void extent_tell ( int32_t x0, int32_t y0, int32_t x1, int32_t y1 );

	bool extent_result ( draw::box& out );
}