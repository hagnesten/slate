#pragma once

#include "base/list/list.h"
#include "base/json/json.h"
#include "draw/canvas/canvas.h"
#include "draw/affine/affine.h"

namespace comp {
	enum class fill_method : int32_t {
		TIME,
		EDGE,
		COUNT
	};

	struct fill {
		fill_method method = fill_method::TIME;
		base::list < float > region;
		int32_t samples = 9;
		double from = 0.0;
		double to = -1.0;
		float soften = 1.0f;
	};

	extern const char* const fill_method_names [ static_cast < int32_t > ( fill_method::COUNT ) ];

	bool fill_method_from ( const char* name, fill_method& out );

	void fill_cover ( const fill& which, const draw::affine& place, int32_t width, int32_t height, base::list < float >& cover );

	void fill_edges ( draw::canvas& picture, const base::list < float >& cover );

	float fill_middle ( float* values, int32_t count );

	void fill_write ( const fill& from, base::json& out );

	bool fill_read ( const base::json& from, fill& out );
}