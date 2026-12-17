#pragma once

#include "draw/surface/surface.h"
#include "studio/motion/motion.h"
#include "host/window/window.h"

namespace studio {
	struct pointer {
		float x = -1.0f;
		float y = -1.0f;
		bool inside = false;
		bool down = false;
		bool pressed = false;
		bool released = false;
		float wheel = 0.0f;
		float wheel_across = 0.0f;
		bool wheel_ctrl = false;
		bool wheel_shift = false;
		bool shift = false;
		bool ctrl = false;
		bool alt = false;
	};

	struct stage_slot {
		uint64_t id = 0;
		motion_value value;
	};

	struct stage_spot {
		uint64_t id = 0;
		draw::rect area;
	};

	struct stage {
		draw::surface* target = nullptr;
		pointer mouse;
		uint64_t held = 0;
		base::list < stage_slot* > blocks;
		base::list < int32_t > index;
		int32_t slot_count = 0;
		base::list < draw::rect > touched;
		base::list < stage_spot > spots;
		base::list < stage_spot > spots_before;
		base::list < host::window_key > keys;
		uint64_t focus = 0;
	};

	extern stage stage_now;

	uint64_t stage_id ( const char* name, uint64_t parent = 0 );

	uint64_t stage_id ( int64_t index, uint64_t parent );

	constexpr int32_t stage_block = 256;

	stage_slot& stage_slot_at ( int32_t at );

	void stage_index_put ( int32_t slot );

	void stage_index_build ( int32_t room );

	motion_value& stage_motion ( uint64_t id, float start );

	bool stage_over ( draw::rect area );

	bool stage_pressed ( uint64_t id, draw::rect area );

	void stage_feed ( host::key code, uint32_t letter, bool ctrl = false, bool shift = false );

	bool stage_key ( host::key code, bool ctrl = false, bool shift = false );

	uint32_t stage_letter ( );

	void stage_mark ( uint64_t id, draw::rect area );

	bool stage_find ( uint64_t id, draw::rect& out );

	bool stage_drag ( uint64_t id, draw::rect area );

	float stage_glow ( uint64_t id, draw::rect area );

	float stage_fade ( uint64_t id, bool on, float seconds = motion_quick );

	float stage_arrive ( uint64_t id, float seconds = motion_normal );

	void stage_begin ( draw::surface& target, const pointer& mouse, double time );

	void stage_end ( );

	void stage_forget ( );
}