#pragma once

#include "media/images/png/png.h"
#include "base/list/list.h"

namespace media {
	constexpr int32_t scene_grid_wide = 16;

	constexpr int32_t scene_grid_tall = 9;

	constexpr int32_t scene_bins = 32;

	struct scene_probe {
		float grid [ scene_grid_wide * scene_grid_tall ] = { };
		float bins [ scene_bins ] = { };
		bool ready = false;
	};

	void scene_probe_of ( const picture& from, scene_probe& out );

	float scene_distance ( const scene_probe& a, const scene_probe& b );

	void scene_cuts ( const base::list < float >& distances, double rate, double sensitivity, base::list < int32_t >& out );
}