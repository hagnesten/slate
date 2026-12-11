#pragma once

#include "base/types/types.h"

namespace proof {
	bool timecode_counts_frames ( );

	bool layout_cuts_stay_on_pixels ( );

	bool frame_draws_the_same_twice ( );

	bool workspace_switch_lands_on_rest ( );

	bool clicks_change_the_workspace ( );

	bool viewer_fits_inside_its_room ( );
}