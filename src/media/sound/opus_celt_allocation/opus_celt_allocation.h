#pragma once

#include "media/sound/opus_range/opus_range.h"

namespace media {
	struct celt_allocation_result {
		int32_t coded_bands = 0;
		int32_t balance = 0;
		int32_t intensity = 0;
		int32_t dual_stereo = 0;
	};

	int32_t celt_pulse_count ( int32_t level );

	int32_t celt_bits_to_pulses ( int32_t band, int32_t lm, int32_t bits );

	int32_t celt_pulses_to_bits ( int32_t band, int32_t lm, int32_t pulses );

	const uint8_t* celt_pulse_cache ( int32_t band, int32_t lm );

	void celt_caps ( int32_t* cap, int32_t lm, int32_t channels );

	celt_allocation_result celt_allocate ( opus_range& from, int32_t start, int32_t end, const int32_t* offsets, const int32_t* cap, int32_t trim, int32_t total, int32_t* pulses, int32_t* fine, int32_t* priority, int32_t channels, int32_t lm );
}