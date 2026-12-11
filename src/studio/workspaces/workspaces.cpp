#include "studio/workspaces/workspaces.h"

const char* const studio::workspace_names [ workspace_count ] = { "Edit", "Motion", "Color", "Audio", "Text", "Track", "Deliver" };

const studio::workspace_plan studio::workspace_plans [ workspace_count ] = {
	{ view_kind::BIN, view_kind::INSPECTOR, view_kind::TIMELINE, 304.0f, 320.0f, 0.42f },
	{ view_kind::EFFECTS, view_kind::INSPECTOR, view_kind::TIMELINE, 264.0f, 344.0f, 0.46f },
	{ view_kind::SCOPES, view_kind::INSPECTOR, view_kind::TIMELINE, 360.0f, 360.0f, 0.30f },
	{ view_kind::BIN, view_kind::MIXER, view_kind::TIMELINE, 264.0f, 416.0f, 0.50f },
	{ view_kind::TEMPLATES, view_kind::CHARACTER, view_kind::TIMELINE, 304.0f, 344.0f, 0.36f },
	{ view_kind::TRACKER, view_kind::INSPECTOR, view_kind::TIMELINE, 304.0f, 320.0f, 0.30f },
	{ view_kind::BIN, view_kind::QUEUE, view_kind::NONE, 304.0f, 440.0f, 0.0f }
};

const char* studio::view_title ( view_kind kind ) {
	const char* const titles [ ] = { "", "Bin", "Viewer", "Inspector", "Timeline", "Effects", "Scopes", "Mixer", "Templates", "Character", "Tracker", "Render queue" };

	return titles [ static_cast < int32_t > ( kind ) ];
}