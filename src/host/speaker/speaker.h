#pragma once

#include "base/list/list.h"

namespace host {
	constexpr int32_t speaker_blocks = 12;

	constexpr int32_t speaker_block_frames = 1024;

	struct speaker_state {
		void* device = nullptr;
		bool allowed = false;
		bool failed = false;
		int32_t rate = 48000;
		int32_t filling = 0;
		int32_t filled = 0;
		base::list < int16_t > samples;
		base::list < uint8_t > blocks;
	};

	extern speaker_state speaker_now;

	bool speaker_open ( int32_t rate );

	int32_t speaker_room ( );

	void speaker_write ( const float* stereo, int32_t frames );

	void speaker_stop ( );

	void speaker_close ( );
}