#pragma once

#include "media/video/av1/av1_state/av1_state.h"

namespace media {
	int32_t av1_grain_random ( av1_grain_state& state, int32_t bits );

	void av1_grain_generate ( av1_grain_state& state, const av1_film_grain& grain, int32_t depth, int32_t sub_x, int32_t sub_y, bool mono );

	void av1_grain_scaling ( int32_t* lut, const int32_t* values, const int32_t* scaling, int32_t count );

	int32_t av1_grain_scale ( const int32_t* lut, int32_t index, int32_t depth );

	void av1_apply_grain ( av1_decoder& decoder, const av1_frame& source, av1_frame& target );
}