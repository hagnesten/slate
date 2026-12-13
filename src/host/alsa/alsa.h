#pragma once

#include "base/types/types.h"

#if defined ( __linux__ )

namespace host {
	struct alsa_interval {
		uint32_t low = 0;
		uint32_t high = ~0u;
		uint32_t flags = 0;
	};

	struct alsa_mask {
		uint32_t bits [ 8 ] = { ~0u, ~0u, ~0u, ~0u, ~0u, ~0u, ~0u, ~0u };
	};

	struct alsa_params {
		uint32_t flags = 0;
		alsa_mask masks [ 3 ];
		alsa_mask spare_masks [ 5 ];
		alsa_interval intervals [ 12 ];
		alsa_interval spare_intervals [ 9 ];
		uint32_t refine = ~0u;
		uint32_t changed = 0;
		uint32_t info = 0;
		uint32_t significant = 0;
		uint32_t rate_top = 0;
		uint32_t rate_bottom = 0;
		uint64_t fifo = 0;
		uint8_t reserved [ 64 ] = { };
	};

	struct alsa_transfer {
		int64_t result = 0;
		void* data = nullptr;
		uint64_t frames = 0;
	};

	struct alsa_state {
		long file = -1;
		int32_t rate = 0;
		int32_t buffer = 0;
		int32_t period = 0;
		bool broken = false;
	};

	constexpr uint32_t alsa_set_params = 0xC2604111u;

	constexpr uint32_t alsa_prepare = 0x00004140u;

	constexpr uint32_t alsa_drop = 0x00004144u;

	constexpr uint32_t alsa_delay = 0x80084121u;

	constexpr uint32_t alsa_write_frames = 0x40184150u;

	constexpr uint32_t alsa_read_frames = 0x80184151u;

	constexpr int32_t alsa_period = 1024;

	constexpr int32_t alsa_periods = 4;

	extern alsa_state alsa_now;

	void alsa_fill ( alsa_params& params, int32_t rate );

	long alsa_device ( int32_t card, int32_t device, bool capture, int32_t rate, int32_t& buffer );

	bool alsa_open ( int32_t rate );

	int32_t alsa_room ( );

	int32_t alsa_write ( const int16_t* stereo, int32_t frames );

	int32_t alsa_read ( long file, int16_t* stereo, int32_t frames );

	void alsa_stop ( );

	void alsa_close ( );
}

#endif