#pragma once

#include "media/sound/aac_sbr_state/aac_sbr_state.h"

namespace media {
	int32_t sbr_round_even ( float value );

	void sbr_sort ( int16_t* values, int32_t count );

	void sbr_turnoff ( sbr_state& sbr );

	void sbr_make_bands ( int16_t* bands, int32_t start, int32_t stop, int32_t count );

	bool sbr_master ( sbr_state& sbr );

	bool sbr_patches ( sbr_state& sbr );

	void sbr_limiter_table ( sbr_state& sbr );

	bool sbr_derived ( sbr_state& sbr );

	void sbr_reset_tables ( sbr_state& sbr );
}