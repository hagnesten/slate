#pragma once

#include "draw/canvas/canvas.h"

namespace draw {
	constexpr int32_t flow_block = 16;

	constexpr int32_t flow_reach = 10;

	struct flow_plane {
		int32_t width = 0;
		int32_t height = 0;
		base::list < float > values;
	};

	struct flow_field {
		int32_t columns = 0;
		int32_t rows = 0;
		base::list < float > vectors;
		base::list < float > texture;
		base::list < float > change;
	};

	void flow_luma ( const canvas& from, flow_plane& out );

	void flow_shrink ( const flow_plane& from, flow_plane& out );

	float flow_cost ( const flow_plane& a, const flow_plane& b, int32_t ax, int32_t ay, int32_t bx, int32_t by, int32_t size );

	void flow_search ( const flow_plane& a, const flow_plane& b, int32_t size, int32_t reach, int32_t scale, flow_field& field );

	void flow_smooth ( flow_field& field );

	void flow_estimate ( const canvas& a, const canvas& b, flow_field& out );

	void flow_sample ( const flow_field& field, float x, float y, float& vx, float& vy );

	void flow_blend ( const canvas& a, const canvas& b, const flow_field& field, float t, canvas& out );
}