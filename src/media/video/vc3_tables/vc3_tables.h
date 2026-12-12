#pragma once

#include "base/types/types.h"

namespace media {
	struct vc3_amplitude {
		uint16_t code = 0;
		uint8_t size = 0;
		uint8_t amp = 0;
		uint8_t run = 0;
		uint8_t index = 0;
	};

	struct vc3_run {
		uint16_t code = 0;
		uint8_t size = 0;
		uint8_t value = 0;
	};

	extern const uint8_t vc3_weights [ 11 ] [ 2 ] [ 64 ];

	extern const vc3_amplitude vc3_amplitudes [ 6 ] [ 257 ];

	extern const vc3_run vc3_runs [ 6 ] [ 62 ];

	extern const vc3_run vc3_dc [ 6 ] [ 14 ];
}