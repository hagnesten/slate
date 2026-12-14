#pragma once

#include "comp/composition/composition.h"
#include "base/list/list.h"

namespace comp {
	struct snap_result {
		float dx = 0.0f;
		float dy = 0.0f;
		bool hit_x = false;
		bool hit_y = false;
		float line_x = 0.0f;
		float line_y = 0.0f;
	};

	void layer_bounds ( const composition& in, const layer& which, double time, float* box );

	void snap_targets ( const composition& in, uint64_t skip, double time, const base::list < float >& guides_x, const base::list < float >& guides_y, base::list < float >& xs, base::list < float >& ys );

	void snap_axis ( float low, float high, const base::list < float >& targets, float reach, bool& hit, float& shift, float& line );

	snap_result snap_box ( const float* box, const base::list < float >& xs, const base::list < float >& ys, float reach );
}