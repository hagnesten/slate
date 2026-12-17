#pragma once

#include "comp/composition/composition.h"

namespace proof {
	bool preview_caches_frames ( );

	bool region_renders_only_inside ( );

	bool proxies_stand_in_for_footage ( );

	bool drafts_compose_smaller ( );

	bool drafts_halve_footage ( );

	bool moving_previews_adapt_and_slice ( );

	const char* twenty_layers ( );

	bool speed_budget_gpu_preview ( );

	bool speed_budget_composition ( );

	bool speed_budget_scrub ( );

	double scrub_step ( comp::composition& open, int32_t index, bool quick, bool& rough, draw::canvas& frame );
}