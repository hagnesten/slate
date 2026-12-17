#pragma once

#include "draw/icons/icons.h"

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
		QUEUE,
		CURVES,
		NODES,
		SCRIPTS,
		PLUGINS,
		PLUGIN_PANELS,
		INFO,
		ALIGN,
		MARKERS,
		EFFECT_CONTROLS,
		PAINT,
		SHORTCUTS,
		SCRIPT_PANELS
	};

	struct workspace_plan {
		view_kind left = view_kind::NONE;
		view_kind right = view_kind::NONE;
		view_kind bottom = view_kind::NONE;
		float left_width = 0.0f;
		float right_width = 0.0f;
		float bottom_share = 0.0f;
	};

	enum class dock_slot : int32_t {
		LEFT,
		RIGHT,
		BOTTOM,
		COUNT
	};

	constexpr int32_t workspace_count = static_cast < int32_t > ( workspace::COUNT );

	constexpr int32_t view_count = static_cast < int32_t > ( view_kind::SCRIPT_PANELS ) + 1;

	constexpr int32_t dock_slot_count = static_cast < int32_t > ( dock_slot::COUNT );

	extern const char* const workspace_names [ workspace_count ];

	extern const char* const view_names [ view_count ];

	extern const char* const dock_slot_names [ dock_slot_count ];

	constexpr workspace_plan workspace_plans [ workspace_count ] = {
		{ view_kind::BIN, view_kind::INSPECTOR, view_kind::TIMELINE, 304.0f, 320.0f, 0.42f },
		{ view_kind::EFFECTS, view_kind::INSPECTOR, view_kind::TIMELINE, 264.0f, 344.0f, 0.46f },
		{ view_kind::SCOPES, view_kind::CURVES, view_kind::TIMELINE, 360.0f, 360.0f, 0.30f },
		{ view_kind::BIN, view_kind::MIXER, view_kind::TIMELINE, 264.0f, 416.0f, 0.50f },
		{ view_kind::TEMPLATES, view_kind::CHARACTER, view_kind::TIMELINE, 304.0f, 344.0f, 0.36f },
		{ view_kind::TRACKER, view_kind::INSPECTOR, view_kind::TIMELINE, 304.0f, 320.0f, 0.30f },
		{ view_kind::BIN, view_kind::QUEUE, view_kind::NONE, 304.0f, 440.0f, 0.0f }
	};

	extern workspace_plan workspace_layouts [ workspace_count ];

	bool view_named ( const char* name, view_kind& out );

	bool dock_slot_named ( const char* name, dock_slot& out );

	view_kind& workspace_slot ( workspace_plan& plan, dock_slot slot );

	void workspace_place ( workspace which, dock_slot slot, view_kind kind );

	void workspace_reset ( workspace which );

	extern const draw::icon workspace_icons [ workspace_count ];

	const char* view_title ( view_kind kind );

	draw::icon view_icon ( view_kind kind );
}