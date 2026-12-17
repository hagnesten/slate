#pragma once

#include "draw/surface/surface.h"

namespace studio {
	constexpr int32_t veil_room = 4;

	struct veil_layer {
		int32_t x = 0;
		int32_t y = 0;
		int32_t w = 0;
		int32_t h = 0;
		base::list < uint32_t > under;
	};

	struct veil_seen {
		uint64_t id = 0;
		uint64_t showing = 0;
	};

	struct veil_state {
		veil_layer layers [ veil_room ];
		int32_t depth = 0;
		base::list < veil_seen > seen;
	};

	extern veil_state veil_now;

	uint32_t veil_mix ( uint32_t under, uint32_t over, int32_t share );

	void veil_begin ( draw::rect area, float alpha );

	void veil_end ( float alpha );

	float veil_enter ( uint64_t id, uint64_t showing, draw::rect area, float seconds );
}