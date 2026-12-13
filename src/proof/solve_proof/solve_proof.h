#pragma once

#include "comp/solve/solve.h"
#include "comp/composition/composition.h"

namespace proof {
	void solve_truth ( int32_t frame, float* camera );

	bool camera_solver_recovers_a_known_move ( );

	bool camera_track_solves_a_rendered_scene ( );

	bool plane_track_follows_a_card ( );

	bool two_point_track_steadies_a_turn ( );

	float solve_shake ( const comp::composition& in, const comp::layer& which );

	bool warp_stabilizer_calms_shake ( );
}