#pragma once

#include "comp/solve/solve.h"

namespace proof {
	void solve_truth ( int32_t frame, float* camera );

	bool camera_solver_recovers_a_known_move ( );

	bool camera_track_solves_a_rendered_scene ( );
}