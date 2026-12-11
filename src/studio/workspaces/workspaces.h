#pragma once

#include "base/types/types.h"

namespace studio {
	enum class workspace : int32_t {
		EDIT,
		MOTION,
		COLOR,
		AUDIO,
		TEXT,
		TRACK,
		DELIVER,
		COUNT
	};

	enum class view_kind : int32_t {
		NONE,
		BIN,
		VIEWER,
		INSPECTOR,
		TIMELINE,
		EFFECTS,
		SCOPES,
		MIXER,
		TEMPLATES,
		CHARACTER,
		TRACKER,
		QUEUE
	};

	struct workspace_plan {
		view_kind left = view_kind::NONE;
		view_kind right = view_kind::NONE;
		view_kind bottom = view_kind::NONE;
		float left_width = 0.0f;
		float right_width = 0.0f;
		float bottom_share = 0.0f;
	};

	constexpr int32_t workspace_count = static_cast < int32_t > ( workspace::COUNT );

	extern const char* const workspace_names [ workspace_count ];

	extern const workspace_plan workspace_plans [ workspace_count ];

	const char* view_title ( view_kind kind );
}