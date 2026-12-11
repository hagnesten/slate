#pragma once

#include "base/types/types.h"

namespace proof {
	bool motion_lands_exactly ( );

	bool motion_can_be_interrupted ( );

	bool motion_levels_shorten_or_skip ( );

	bool theme_tones_keep_contrast ( );

	bool round_shapes_cover_whole_pixels ( );

	bool spacing_audit_finds_nothing ( );
}