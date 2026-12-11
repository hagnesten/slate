#pragma once

#include "draw/surface/surface.h"
#include "studio/motion/motion.h"

namespace studio {
	struct pointer {
		float x = -1.0f;
		float y = -1.0f;
		bool inside = false;
		bool down = false;
		bool pressed = false;
		bool released = false;
		float wheel = 0.0f;
	};

	struct stage_slot {
		uint64_t id = 0;
		motion_value value;
	};

	struct stage {
		draw::surface* target = nullptr;
		pointer mouse;
		uint64_t held = 0;
		base::list < stage_slot > slots;
		base::list < draw::rect > touched;
	};

	extern stage stage_now;

	uint64_t stage_id ( const char* name, uint64_t parent = 0 );

	uint64_t stage_id ( int64_t index, uint64_t parent );

	motion_value& stage_motion ( uint64_t id, float start );

	bool stage_over ( draw::rect area );

	bool stage_pressed ( uint64_t id, draw::rect area );

	bool stage_drag ( uint64_t id, draw::rect area );

	float stage_glow ( uint64_t id, draw::rect area );

	void stage_begin ( draw::surface& target, const pointer& mouse, double time );

	void stage_end ( );

	void stage_forget ( );
}