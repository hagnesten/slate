#include "studio/workspaces/workspaces.h"
#include "base/strings/strings.h"

const char* const studio::workspace_names [ workspace_count ] = { "Edit", "Motion", "Color", "Audio", "Text", "Track", "Deliver" };

studio::workspace_plan studio::workspace_layouts [ workspace_count ] = {
	workspace_plans [ 0 ],
	workspace_plans [ 1 ],
	workspace_plans [ 2 ],
	workspace_plans [ 3 ],
	workspace_plans [ 4 ],
	workspace_plans [ 5 ],
	workspace_plans [ 6 ]
};

const char* const studio::view_names [ view_count ] = { "none", "bin", "viewer", "inspector", "timeline", "effects", "scopes", "mixer", "templates", "character", "tracker", "queue", "curves", "nodes", "scripts", "plugins", "plugin_panels", "info", "align", "markers", "effect_controls", "paint", "shortcuts", "script_panels" };

const char* const studio::dock_slot_names [ dock_slot_count ] = { "left", "right", "bottom" };

bool studio::view_named ( const char* name, view_kind& out ) {
	for ( int32_t i = 0; i < view_count; i++ ) {
		if ( !base::equal_loose ( name, view_names [ i ] ) && !base::equal_loose ( name, view_title ( static_cast < view_kind > ( i ) ) ) )
			continue;

		out = static_cast < view_kind > ( i );

		return i > 0 || base::equal_loose ( name, "none" );
	}

	return false;
}

bool studio::dock_slot_named ( const char* name, dock_slot& out ) {
	for ( int32_t i = 0; i < dock_slot_count; i++ ) {
		if ( !base::equal_loose ( name, dock_slot_names [ i ] ) )
			continue;

		out = static_cast < dock_slot > ( i );

		return true;
	}

	return false;
}

studio::view_kind& studio::workspace_slot ( workspace_plan& plan, dock_slot slot ) {
	if ( slot == dock_slot::LEFT )
		return plan.left;

	if ( slot == dock_slot::RIGHT )
		return plan.right;

	return plan.bottom;
}

void studio::workspace_place ( workspace which, dock_slot slot, view_kind kind ) {
	workspace_plan& plan = workspace_layouts [ static_cast < int32_t > ( which ) ];
	view_kind& target = workspace_slot ( plan, slot );
	view_kind was = target;

	for ( int32_t i = 0; i < dock_slot_count; i++ ) {
		view_kind& other = workspace_slot ( plan, static_cast < dock_slot > ( i ) );

		if ( i != static_cast < int32_t > ( slot ) && kind != view_kind::NONE && other == kind )
			other = was;
	}

	target = kind;

	if ( plan.left_width < 1.0f )
		plan.left_width = 304.0f;

	if ( plan.right_width < 1.0f )
		plan.right_width = 304.0f;

	if ( plan.bottom_share <= 0.0f )
		plan.bottom_share = 0.36f;
}

void studio::workspace_reset ( workspace which ) {
	workspace_layouts [ static_cast < int32_t > ( which ) ] = workspace_plans [ static_cast < int32_t > ( which ) ];
}

const draw::icon studio::workspace_icons [ workspace_count ] = { draw::icon::EDIT, draw::icon::MOTION, draw::icon::COLOR, draw::icon::AUDIO, draw::icon::TEXT, draw::icon::TRACK, draw::icon::DELIVER };

draw::icon studio::view_icon ( view_kind kind ) {
	const draw::icon icons [ ] = { draw::icon::NONE, draw::icon::BIN, draw::icon::VIEWER, draw::icon::INSPECTOR, draw::icon::TIMELINE, draw::icon::EFFECTS, draw::icon::SCOPES, draw::icon::MIXER, draw::icon::TEMPLATES, draw::icon::CHARACTER, draw::icon::TRACK, draw::icon::QUEUE, draw::icon::COLOR, draw::icon::COMP, draw::icon::SCRIPT, draw::icon::FX, draw::icon::INSPECTOR, draw::icon::SCOPES, draw::icon::INSPECTOR, draw::icon::TIMELINE, draw::icon::FX, draw::icon::INSPECTOR, draw::icon::INSPECTOR, draw::icon::SCRIPT };

	return icons [ static_cast < int32_t > ( kind ) ];
}

const char* studio::view_title ( view_kind kind ) {
	const char* const titles [ ] = { "", "Bin", "Viewer", "Inspector", "Timeline", "Effects", "Scopes", "Mixer", "Templates", "Character", "Tracker", "Render queue", "Curves", "Node view", "Scripts", "Plugins", "Plugin panels", "Info", "Align", "Markers", "Effect controls", "Paint", "Shortcuts", "Script panels" };

	return titles [ static_cast < int32_t > ( kind ) ];
}