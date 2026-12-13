#pragma once

#include "comp/bezier/bezier.h"
#include "base/text/text.h"

namespace comp {
	constexpr int32_t merge_count = 4;

	extern const char* const merge_modes [ merge_count ];

	struct shape_part {
		base::text form;
		base::text merge;
		float x = 0.0f;
		float y = 0.0f;
		float width = 100.0f;
		float height = 100.0f;
		float roundness = 0.0f;
		float inner = 50.0f;
		int32_t points = 5;
		bezier path;
	};

	struct path_key {
		double time = 0.0;
		bezier shape;
	};

	int32_t merge_find ( const char* name );

	void part_outline ( const shape_part& from, draw::outline& out );

	void part_write ( const shape_part& from, base::json& out );

	void part_read ( const base::json& from, shape_part& out );

	void path_at ( const bezier& rest, const base::list < path_key >& keys, double time, bezier& out );

	void path_keys_write ( const base::list < path_key >& from, base::json& out );

	void path_keys_read ( const base::json* from, base::list < path_key >& out );

	void cover_merge ( draw::cover& into, const draw::cover& with, int32_t mode );
}