#pragma once

#include "base/list/list.h"

namespace comp {
	struct solve_input {
		int32_t frames = 0;
		int32_t points = 0;
		float width = 0.0f;
		float height = 0.0f;
		float focal = 1.0f;
		float depth = 1000.0f;
		base::list < float > seen;
		base::list < uint8_t > present;
	};

	struct solve_result {
		base::list < float > cameras;
		base::list < float > places;
		float error = 0.0f;
		int32_t rounds = 0;
	};

	void solve_axes ( const float* camera, float* across, float* down, float* facing );

	bool solve_project ( const solve_input& from, const float* camera, const float* place, float& u, float& v );

	void solve_point ( const solve_input& from, const base::list < float >& depths, int32_t point, float* place );

	float solve_residuals ( const solve_input& from, const base::list < float >& cameras, const base::list < float >& depths, base::list < float >& out );

	bool solve_linear ( base::list < double >& matrix, base::list < double >& vector, int32_t size );

	bool solve_homography ( const float* from, const float* to, const uint8_t* used, int32_t count, double* h );

	void solve_map ( const double* h, float x, float y, float& out_x, float& out_y );

	bool solve_camera ( const solve_input& from, solve_result& out );

	float solve_refine ( const solve_input& from, base::list < float >& cameras, base::list < float >& depths, int32_t& rounds );
}