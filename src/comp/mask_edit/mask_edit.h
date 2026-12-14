#pragma once

#include "comp/mask/mask.h"
#include "comp/bezier/bezier.h"

namespace comp {
	enum class point_part : int32_t {
		VERTEX,
		IN,
		OUT
	};

	constexpr float mask_circle_kappa = 0.5522847f;

	constexpr int32_t mask_segment_steps = 32;

	void mask_points ( const mask& from, double time, bezier& out );

	void mask_store ( mask& into, double time, const bezier& absolute );

	void bezier_point ( const bezier& path, int32_t segment, float t, float& x, float& y );

	void bezier_split ( bezier& path, int32_t segment, float t );

	bool bezier_nearest ( const bezier& path, float x, float y, float reach, int32_t& segment, float& t );

	int32_t bezier_vertex_near ( const bezier& path, float x, float y, float reach );

	void bezier_set_part ( bezier& path, int32_t index, point_part part, float x, float y, bool linked );

	void bezier_remove ( bezier& path, int32_t index );
}