#pragma once

#include "base/types/types.h"

namespace studio {
	enum class motion_level : int32_t {
		FULL,
		REDUCED,
		OFF
	};

	enum class motion_ease : int32_t {
		OUT,
		IN_OUT,
		LINEAR
	};

	constexpr float motion_quick = 0.09f;

	constexpr float motion_normal = 0.16f;

	constexpr float motion_slow = 0.26f;

	struct motion_value {
		float from = 0.0f;
		float to = 0.0f;
		float now = 0.0f;
		double started = 0.0;
		float seconds = 0.0f;
		motion_ease ease = motion_ease::OUT;
		bool moving = false;
	};

	struct motion_state {
		motion_level level = motion_level::FULL;
		double time = 0.0;
		int32_t moving = 0;
	};

	extern motion_state motion_shared;

	float ease_at ( motion_ease ease, float t );

	float motion_length ( float seconds );

	void motion_begin ( double time );

	bool motion_busy ( );

	void motion_snap ( motion_value& value, float to );

	void motion_aim ( motion_value& value, float to, float seconds = motion_normal, motion_ease ease = motion_ease::OUT );

	float motion_read ( motion_value& value );
}