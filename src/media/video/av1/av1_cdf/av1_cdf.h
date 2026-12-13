#pragma once

#include "media/video/av1/av1_state/av1_state.h"

namespace media {
	void av1_init_mode_cdfs ( av1_cdfs& into );

	void av1_init_coef_cdfs ( av1_cdfs& into, int32_t base_q );

	void av1_reset_counts ( av1_cdfs& into );
}