#include "fx/extent/extent.h"

fx::extent_state fx::extent_now;

void fx::extent_offer ( const draw::box& within ) {
	extent_now.offered = !within.whole;
	extent_now.offer = within;
}

void fx::extent_enter ( ) {
	extent_now.depth++;
	extent_now.known = false;

	if ( extent_now.depth < extent_room ) {
		extent_level& level = extent_now.levels [ extent_now.depth ];

		level.given = extent_now.offered;
		level.told = false;
		level.within = extent_now.offer;
		level.after = extent_now.offer;
	}

	extent_now.offered = false;
}

void fx::extent_leave ( ) {
	extent_now.known = false;

	if ( extent_now.depth < extent_room ) {
		const extent_level& level = extent_now.levels [ extent_now.depth ];

		extent_now.known = level.given && level.told;
		extent_now.last = level.after;
	}

	extent_now.depth--;
	extent_now.offered = false;
}

const draw::box* fx::extent_within ( ) {
	if ( extent_now.depth < 1 || extent_now.depth >= extent_room || !extent_now.levels [ extent_now.depth ].given )
		return nullptr;

	return &extent_now.levels [ extent_now.depth ].within;
}

void fx::extent_tell ( int32_t x0, int32_t y0, int32_t x1, int32_t y1 ) {
	if ( extent_now.depth < 1 || extent_now.depth >= extent_room || !extent_now.levels [ extent_now.depth ].given )
		return;

	extent_level& level = extent_now.levels [ extent_now.depth ];

	level.told = true;
	draw::box_add ( level.after, x0, y0, x1, y1 );
}

bool fx::extent_result ( draw::box& out ) {
	bool known = extent_now.known;

	extent_now.known = false;

	if ( known )
		out = extent_now.last;

	return known;
}