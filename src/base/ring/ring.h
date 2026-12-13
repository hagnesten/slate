#pragma once

#include "base/list/list.h"

namespace base {
	struct sound_ring {
		list < int16_t > samples;
		volatile int64_t written = 0;
		volatile int64_t read = 0;
		int32_t frames = 0;
	};

	void ring_make ( sound_ring& ring, int32_t frames );

	int32_t ring_room ( const sound_ring& ring );

	int32_t ring_put ( sound_ring& ring, const int16_t* stereo, int32_t frames );

	int32_t ring_take ( sound_ring& ring, int16_t* stereo, int32_t frames );

	void ring_drop ( sound_ring& ring );
}