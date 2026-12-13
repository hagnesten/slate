#pragma once

#include "media/sound/opus_range/opus_range.h"

namespace media {
	int32_t celt_laplace ( opus_range& from, uint32_t frequency, int32_t decay );

	void celt_coarse_energy ( opus_range& from, float* energy, int32_t start, int32_t end, bool intra, int32_t channels, int32_t lm );

	void celt_fine_energy ( opus_range& from, float* energy, int32_t start, int32_t end, const int32_t* fine, int32_t channels );

	void celt_energy_finalise ( opus_range& from, float* energy, int32_t start, int32_t end, const int32_t* fine, const int32_t* priority, int32_t bits_left, int32_t channels );
}