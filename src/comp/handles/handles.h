#pragma once

#include "comp/composition/composition.h"
#include "draw/affine/affine.h"

namespace comp {
	enum class handle_kind : int32_t {
		NONE,
		MOVE,
		ANCHOR,
		ROTATE,
		TOP_LEFT,
		TOP,
		TOP_RIGHT,
		RIGHT,
		BOTTOM_RIGHT,
		BOTTOM,
		BOTTOM_LEFT,
		LEFT,
		COUNT
	};

	constexpr int32_t handle_count = static_cast < int32_t > ( handle_kind::COUNT );

	struct grip {
		float position [ 4 ] = { };
		float anchor [ 4 ] = { };
		float scale [ 4 ] = { 100.0f, 100.0f, 100.0f, 0.0f };
		float rotation [ 4 ] = { };
	};

	struct handle_text_cache {
		uint64_t layer = 0;
		base::text words;
		float size = -1.0f;
		float tracking = 0.0f;
		float leading = 0.0f;
		int32_t align = 0;
		bool bold = false;
		base::text font;
		float shape [ 7 ] = { };
		float box [ 4 ] = { };
		bool valid = false;
	};

	extern handle_text_cache handle_text_now;

	extern const char* const handle_names [ handle_count ];

	bool handle_find ( const char* name, handle_kind& out );

	bool handle_able ( const layer& which );

	float handle_width ( const layer& which );

	float handle_height ( const layer& which );

	bool handle_text_box ( const composition& in, const layer& which, double time, float* box );

	void handle_spot ( const composition& in, const layer& which, double time, handle_kind kind, float& x, float& y );

	void grip_read ( const composition& in, const layer& which, double time, grip& out );

	draw::affine handle_parent ( const composition& in, const layer& which, double time );

	void handle_to_parent ( const composition& in, const layer& which, double time, float comp_x, float comp_y, float& x, float& y );

	void handle_move ( const composition& in, const layer& which, double time, const grip& start, handle_kind kind, float from_x, float from_y, float to_x, float to_y, bool even, grip& out );

	void grip_write ( composition& in, layer& which, const grip& values );

	handle_kind handle_hit ( const composition& in, const layer& which, double time, float comp_x, float comp_y, float reach, float turn_reach );

	layer* handle_pick ( composition& in, double time, float comp_x, float comp_y );
}