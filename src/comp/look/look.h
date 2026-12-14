#pragma once

#include "comp/composition/composition.h"

namespace comp {
	enum class look_kind : int32_t {
		ACTIVE,
		FRONT,
		LEFT,
		TOP,
		BACK,
		RIGHT,
		BOTTOM,
		CUSTOM_1,
		CUSTOM_2,
		CUSTOM_3,
		COUNT
	};

	constexpr int32_t look_count = static_cast < int32_t > ( look_kind::COUNT );

	constexpr int32_t look_customs = 3;

	constexpr float look_far = 400.0f;

	constexpr float look_flat_scale = 0.5f;

	struct look_state {
		look_kind view = look_kind::ACTIVE;
		float orbit_across [ look_customs ] = { -35.0f, 0.0f, 35.0f };
		float orbit_down [ look_customs ] = { -25.0f, -35.0f, -25.0f };
		float distance [ look_customs ] = { 1.6f, 1.6f, 1.6f };
	};

	extern look_state look_now;

	extern const char* const look_names [ look_count ];

	extern const char* const look_titles [ look_count ];

	bool look_find ( const char* name, look_kind& out );

	bool look_camera ( const composition& in, float* eye, float* zoom, float* pan, float* lean, float* roll );

	uint64_t look_key ( );
}