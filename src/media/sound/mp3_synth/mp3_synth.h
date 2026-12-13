#pragma once

#include "base/types/types.h"

namespace media {
	constexpr int32_t mp3_subbands = 32;

	constexpr int32_t mp3_slots = 18;

	struct mp3_synth {
		float overlap [ 2 ] [ mp3_subbands ] [ mp3_slots ] = { };
		float history [ 2 ] [ 1024 ] = { };
		int32_t offset [ 2 ] = { };
		float long_cos [ 36 ] [ 18 ] = { };
		float short_cos [ 12 ] [ 6 ] = { };
		float windows [ 4 ] [ 36 ] = { };
		float matrix [ 64 ] [ 32 ] = { };
	};

	void mp3_synth_prepare ( mp3_synth& synth );

	void mp3_synth_reset ( mp3_synth& synth );

	void mp3_subband ( mp3_synth& synth, int32_t channel, int32_t band, const float* lines, int32_t kind, float* slots );

	void mp3_hybrid ( mp3_synth& synth, int32_t channel, const float* lines, int32_t block_type, int32_t long_end, float* times );

	void mp3_polyphase ( mp3_synth& synth, int32_t channel, const float* times, float* out, int32_t stride );
}