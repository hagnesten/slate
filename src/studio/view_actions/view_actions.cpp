#include "studio/view_actions/view_actions.h"
#include "studio/panel_actions/panel_actions.h"
#include "studio/scripts_actions/scripts_actions.h"
#include "studio/expression_actions/expression_actions.h"
#include "studio/script_folders/script_folders.h"
#include "studio/script_ui_actions/script_ui_actions.h"
#include "studio/preview_actions/preview_actions.h"
#include "studio/viewer_actions/viewer_actions.h"
#include "studio/info_actions/info_actions.h"
#include "studio/tracker_actions/tracker_actions.h"
#include "studio/brush_actions/brush_actions.h"
#include "studio/shortcut_actions/shortcut_actions.h"
#include "studio/frame/frame.h"
#include "studio/finder/finder.h"
#include "studio/watch/watch.h"
#include "studio/theme/theme.h"
#include "studio/motion/motion.h"
#include "actions/registry/registry.h"
#include "actions/comp_actions/comp_actions.h"
#include "workbench/playback/playback.h"
#include "workbench/views/inspector/inspector.h"
#include "workbench/views/bin/bin.h"
#include "workbench/views/scopes/scopes.h"
#include "workbench/views/graph/graph.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/views/timeline_tools/timeline_tools.h"
#include "workbench/views/timeline/timeline.h"
#include "studio/scale/scale.h"
#include "studio/stage/stage.h"
#include "comp/compose/compose.h"
#include "base/math/math.h"
#include "comp/project/project.h"
#include "comp/nodes/nodes.h"
#include "comp/mix/mix.h"
#include "actions/args/args.h"
#include "studio/workspaces/workspaces.h"
#include "host/speaker/speaker.h"
#include "base/strings/strings.h"

bool studio::view_bin_search ( const base::json& args, base::json& result, base::writer& error ) {
	studio::field_set ( workbench::bin_now.search, base::json_text ( args, "text", "" ) );

	base::json& names = base::json_set ( result, "shown" );

	names.kind = base::json_kind::ARRAY;

	for ( const comp::composition& each : comp::project_now.comps ) {
		if ( !workbench::bin_shows ( each.name.get ( ) ) )
			continue;

		base::json& one = base::json_add ( names );

		one.kind = base::json_kind::STRING;
		one.string = each.name;
	}

	for ( const comp::footage& each : comp::project_now.media ) {
		if ( !workbench::bin_shows ( each.name.get ( ) ) )
			continue;

		base::json& one = base::json_add ( names );

		one.kind = base::json_kind::STRING;
		one.string = each.name;
	}

	return true;
}

bool studio::view_theme ( const base::json& args, base::json& result, base::writer& error ) {
	const char* wanted = base::json_text ( args, "theme", "" );

	if ( wanted [ 0 ] && !base::equal_loose ( wanted, "dark" ) && !base::equal_loose ( wanted, "light" ) ) {
		error.add ( "theme must be dark or light" );

		return false;
	}

	theme_fade ( wanted [ 0 ] ? base::equal_loose ( wanted, "dark" ) : !theme_now.dark );
	base::json_put ( result, "theme", theme_now.dark ? "dark" : "light" );

	return true;
}

bool studio::view_motion ( const base::json& args, base::json& result, base::writer& error ) {
	const char* const names [ 3 ] = { "full", "reduced", "off" };
	const char* wanted = base::json_text ( args, "level", "" );
	int32_t found = -1;

	for ( int32_t i = 0; i < 3; i++ )
		if ( base::equal_loose ( wanted, names [ i ] ) )
			found = i;

	if ( !wanted [ 0 ] )
		found = ( static_cast < int32_t > ( motion_shared.level ) + 1 ) % 3;

	if ( found < 0 ) {
		error.add ( "level must be full, reduced or off" );

		return false;
	}

	motion_shared.level = static_cast < motion_level > ( found );
	base::json_put ( result, "level", names [ found ] );

	return true;
}

bool studio::view_workspace ( const base::json& args, base::json& result, base::writer& error ) {
	const char* wanted = base::json_text ( args, "name", "" );

	for ( int32_t i = 0; i < workspace_count; i++ ) {
		if ( !base::equal_loose ( wanted, workspace_names [ i ] ) )
			continue;

		frame_now.active = static_cast < workspace > ( i );
		base::json_put ( result, "workspace", workspace_names [ i ] );

		return true;
	}

	error.add ( "name must be one of edit, motion, color, audio, text, track, deliver" );

	return false;
}

bool studio::view_finder ( const base::json& args, base::json& result, base::writer& error ) {
	finder_open ( );
	base::json_put ( result, "open", true );

	return true;
}

bool studio::play_toggle ( const base::json& args, base::json& result, base::writer& error ) {
	if ( !comp::project_comp ( comp::project_now.active ) ) {
		error.add ( "no composition is open" );

		return false;
	}

	workbench::playback_set ( !workbench::playback_now.playing );
	base::json_put ( result, "playing", workbench::playback_now.playing );

	return true;
}

bool studio::play_stop ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::playback_set ( false );
	base::json_put ( result, "playing", false );

	return true;
}

bool studio::play_sound ( const base::json& args, base::json& result, base::writer& error ) {
	const comp::composition* open = comp::project_comp ( comp::project_now.active );

	workbench::playback_now.muted = !base::json_flag ( args, "on", workbench::playback_now.muted );

	if ( workbench::playback_now.muted )
		host::speaker_stop ( );

	base::json_put ( result, "on", !workbench::playback_now.muted );
	base::json_put ( result, "playing", workbench::playback_now.playing );
	base::json_put ( result, "has_sound", open && comp::mix_heard ( *open ) );
	base::json_put ( result, "speaker", host::speaker_now.device ? "open" : host::speaker_now.failed ? "unavailable" : "idle" );

	return true;
}

bool studio::view_angles ( const base::json& args, base::json& result, base::writer& error ) {
	const comp::composition* open = comp::project_comp ( comp::project_now.active );

	workbench::viewer_now.angles = base::json_flag ( args, "on", !workbench::viewer_now.angles );
	base::json_put ( result, "angles", workbench::viewer_now.angles );
	base::json_put ( result, "cameras", static_cast < double > ( open ? open->angles.count ( ) : 0 ) );

	return true;
}

bool studio::view_graph ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::graph_now.on = base::json_flag ( args, "on", !workbench::graph_now.on );
	base::json_put ( result, "graph", workbench::graph_now.on );

	return true;
}

bool studio::view_timeline ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::timeline_state& state = workbench::timeline_now;

	if ( base::json_flag ( args, "fit", false ) ) {
		state.zoom = 1.0f;
		state.across = 0.0f;
	}

	state.zoom = base::clamp ( static_cast < float > ( base::json_number ( args, "zoom", state.zoom ) ), 1.0f, workbench::timeline_zoom_most );
	state.start = base::json_number ( args, "start", -1.0 );
	state.down = base::most ( static_cast < float > ( base::json_number ( args, "row", static_cast < double > ( state.down / px ( 28.0f ) ) ) ), 0.0f ) * px ( 28.0f );
	base::json_put ( result, "zoom", static_cast < double > ( state.zoom ) );
	base::json_put ( result, "row", static_cast < double > ( state.down / px ( 28.0f ) ) );

	if ( state.start >= 0.0 )
		base::json_put ( result, "start", state.start );

	return true;
}

bool studio::scope_read ( const base::json& args, base::json& result, base::writer& error ) {
	const comp::composition* open = comp::project_comp ( comp::project_now.active );
	draw::canvas frame;

	if ( !open ) {
		error.add ( "no composition is open" );

		return false;
	}

	double time = base::clamp ( base::json_number ( args, "time", open->time ), 0.0, open->duration );
	workbench::scope_reading* reading = new ( base::allocate ( sizeof ( workbench::scope_reading ) ) ) workbench::scope_reading ( );

	comp::compose_frame ( *open, time, frame );
	workbench::scope_measure ( frame, *reading );
	base::json_put ( result, "comp", open->name.get ( ) );
	base::json_put ( result, "time", time );
	base::json_put ( result, "average", static_cast < double > ( reading->average ) );
	base::json_put ( result, "darkest", static_cast < double > ( reading->darkest ) );
	base::json_put ( result, "brightest", static_cast < double > ( reading->brightest ) );
	base::json_put ( result, "black_share", static_cast < double > ( reading->crushed ) );
	base::json_put ( result, "clipped_share", static_cast < double > ( reading->clipped ) );
	base::json_put ( result, "red_average", static_cast < double > ( reading->channel_average [ 0 ] ) );
	base::json_put ( result, "green_average", static_cast < double > ( reading->channel_average [ 1 ] ) );
	base::json_put ( result, "blue_average", static_cast < double > ( reading->channel_average [ 2 ] ) );
	base::json_put ( result, "saturation_average", static_cast < double > ( reading->chroma_average * 2.0f ) );
	base::json_put ( result, "saturation_peak", static_cast < double > ( reading->chroma_peak * 2.0f ) );
	base::json_put ( result, "hue", static_cast < double > ( reading->hue ) );
	base::release ( reading );

	return true;
}

bool studio::inspector_open ( const base::json& args, base::json& result, base::writer& error ) {
	const char* what = base::json_text ( args, "list", "" );
	uint64_t chosen = comp::project_now.selected;

	if ( chosen == 0 || ( !base::equal ( what, "blend" ) && !base::equal ( what, "matte" ) && !base::equal ( what, "matte_mode" ) && !base::equal ( what, "expression" ) && !base::equal ( what, "none" ) ) ) {
		error.add ( chosen == 0 ? "select a layer first" : "list must be blend, matte, matte_mode, expression or none" );

		return false;
	}

	workbench::inspector_now.helping = false;

	if ( base::equal ( what, "expression" ) ) {
		comp::composition* open = comp::project_comp ( comp::project_now.active );
		comp::layer* on = open ? comp::composition_layer ( *open, chosen ) : nullptr;
		const char* path = base::json_text ( args, "property", "" );
		comp::property* found = on ? comp::layer_property ( *on, path ) : nullptr;

		if ( !found ) {
			error.add ( "the selected layer has no property '" ).add ( path ).add ( "'" );

			return false;
		}

		workbench::inspector_now.editing = workbench::inspector_property_id ( *on, path );
		workbench::inspector_now.note = base::text ( );
		studio::field_set ( workbench::inspector_now.draft, found->expression.get ( ) );
		studio::stage_now.focus = studio::stage_id ( "expression", workbench::inspector_now.editing );
		base::json_put ( result, "list", what );
		base::json_put ( result, "property", path );

		return true;
	}
	workbench::inspector_now.picking = base::equal ( what, "none" ) ? 0 : studio::stage_id ( what, studio::stage_id ( static_cast < int64_t > ( chosen ), studio::stage_id ( "inspector_layer" ) ) );
	base::json_put ( result, "list", what );

	return true;
}

bool studio::graph_mode ( const base::json& args, base::json& result, base::writer& error ) {
	const char* mode = base::json_text ( args, "mode", "" );

	if ( !base::equal ( mode, "value" ) && !base::equal ( mode, "speed" ) ) {
		error.add ( "mode must be value or speed" );

		return false;
	}

	workbench::graph_now.on = true;
	workbench::graph_now.speed = base::equal ( mode, "speed" );
	base::json_put ( result, "mode", mode );

	return true;
}

bool studio::timeline_tool_pick ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::timeline_tool picked = workbench::timeline_tool::SELECT;

	if ( !workbench::timeline_tool_from ( base::json_text ( args, "tool", "" ), picked ) ) {
		error.add ( "tool must be select, ripple, roll, slip or slide" );

		return false;
	}

	workbench::timeline_tools_now.tool = picked;
	base::json_put ( result, "tool", workbench::timeline_tool_names [ static_cast < int32_t > ( picked ) ] );

	return true;
}

bool studio::scope_view ( const base::json& args, base::json& result, base::writer& error ) {
	const char* wanted = base::json_text ( args, "scope", "" );
	int32_t found = -1;

	for ( int32_t i = 0; i < 3; i++ )
		if ( base::equal_loose ( wanted, workbench::scope_mode_names [ i ] ) || ( i == 2 && base::equal_loose ( wanted, "vector" ) ) )
			found = i;

	if ( wanted [ 0 ] && found < 0 ) {
		error.add ( "scope must be waveform, parade or vectorscope" );

		return false;
	}

	workbench::scopes_now.mode = static_cast < workbench::scope_mode > ( found >= 0 ? found : ( static_cast < int32_t > ( workbench::scopes_now.mode ) + 1 ) % 3 );
	base::json_put ( result, "scope", workbench::scope_mode_names [ static_cast < int32_t > ( workbench::scopes_now.mode ) ] );

	return true;
}

bool studio::play_back ( const base::json& args, base::json& result, base::writer& error ) {
	base::json step;

	base::json_put ( step, "frames", -1.0 );

	return actions::comp_step ( step, result, error );
}

bool studio::play_start ( const base::json& args, base::json& result, base::writer& error ) {
	base::json step;

	base::json_put ( step, "to", "start" );

	return actions::comp_step ( step, result, error );
}

bool studio::play_end ( const base::json& args, base::json& result, base::writer& error ) {
	base::json step;

	base::json_put ( step, "to", "end" );

	return actions::comp_step ( step, result, error );
}

bool studio::view_help ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::inspector_now.helping = base::json_flag ( args, "open", !workbench::inspector_now.helping );
	base::json_put ( result, "open", workbench::inspector_now.helping );

	return true;
}

bool studio::view_watch ( const base::json& args, base::json& result, base::writer& error ) {
	const char* pace = base::json_text ( args, "pace", "" );
	int32_t found = -1;

	for ( int32_t i = 0; i < 3; i++ )
		if ( base::equal_loose ( pace, watch_paces [ i ] ) )
			found = i;

	if ( pace [ 0 ] && found < 0 ) {
		error.add ( "pace must be slow, normal or fast" );

		return false;
	}

	if ( found >= 0 )
		watch_now.pace = found;

	bool only_settings = base::json_find ( args, "pace" ) || base::json_find ( args, "paused" ) || base::json_find ( args, "stopped" );

	watch_now.on = base::json_flag ( args, "on", only_settings ? watch_now.on : !watch_now.on );
	watch_now.paused = base::json_flag ( args, "paused", watch_now.paused );
	watch_now.stopped = base::json_flag ( args, "stopped", watch_now.stopped );
	base::json_put ( result, "on", watch_now.on );
	base::json_put ( result, "pace", watch_paces [ watch_now.pace ] );
	base::json_put ( result, "paused", watch_now.paused );
	base::json_put ( result, "stopped", watch_now.stopped );
	base::json_put ( result, "waiting", static_cast < double > ( watch_now.waiting.count ( ) ) );

	return true;
}

bool studio::view_state ( const base::json& args, base::json& result, base::writer& error ) {
	const char* const levels [ 3 ] = { "full", "reduced", "off" };

	base::json_put ( result, "workspace", workspace_names [ static_cast < int32_t > ( frame_now.active ) ] );
	base::json_put ( result, "theme", theme_now.dark ? "dark" : "light" );
	base::json_put ( result, "motion", levels [ static_cast < int32_t > ( motion_shared.level ) ] );
	base::json_put ( result, "finder_open", finder_now.open );
	base::json_put ( result, "playing", workbench::playback_now.playing );
	base::json_put ( result, "help_open", workbench::inspector_now.helping );
	base::json_put ( result, "watch", watch_now.on );

	return true;
}

bool studio::node_graph ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = actions::args_comp ( args, error );
	comp::node_graph graph;
	base::json nodes;
	base::json links;

	if ( !in )
		return false;

	comp::node_build ( *in, graph );
	nodes.kind = base::json_kind::ARRAY;
	links.kind = base::json_kind::ARRAY;

	for ( const comp::node_item& each : graph.items ) {
		base::json made;

		made.kind = base::json_kind::OBJECT;
		base::json_put ( made, "name", each.name.get ( ) );
		base::json_put ( made, "kind", comp::node_kind_names [ static_cast < int32_t > ( each.kind ) ] );
		base::json_put ( made, "detail", each.detail.get ( ) );
		base::json_put ( made, "column", static_cast < double > ( each.column ) );
		base::json_put ( made, "row", static_cast < double > ( each.row ) );
		base::json_add ( nodes ) = made;
	}

	for ( const comp::node_link& each : graph.links ) {
		base::json made;

		made.kind = base::json_kind::OBJECT;
		base::json_put ( made, "from", graph.items [ each.from ].name.get ( ) );
		base::json_put ( made, "to", graph.items [ each.to ].name.get ( ) );
		base::json_put ( made, "kind", comp::link_kind_names [ static_cast < int32_t > ( each.kind ) ] );
		base::json_add ( links ) = made;
	}

	base::json_put ( result, "comp", in->name.get ( ) );
	base::json_put ( result, "count", static_cast < double > ( graph.items.count ( ) ) );
	base::json_set ( result, "nodes" ) = nodes;
	base::json_set ( result, "links" ) = links;

	return true;
}

bool studio::node_view_show ( const base::json& args, base::json& result, base::writer& error ) {
	dock_slot slot = dock_slot::BOTTOM;
	const char* named = base::json_text ( args, "slot", "bottom" );

	if ( !dock_slot_named ( named, slot ) ) {
		error.add ( "slot must be left, right or bottom" );

		return false;
	}

	workspace_place ( frame_now.active, slot, view_kind::NODES );
	base::json_put ( result, "workspace", workspace_names [ static_cast < int32_t > ( frame_now.active ) ] );
	base::json_put ( result, "slot", dock_slot_names [ static_cast < int32_t > ( slot ) ] );

	return true;
}

bool studio::reveal_with ( const char* what, base::json& result, base::writer& error ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );

	if ( !open ) {
		error.add ( "no composition is open" );

		return false;
	}

	if ( !workbench::timeline_reveal ( *open, what, error ) )
		return false;

	workbench::timeline_lines_build ( *open, workbench::timeline_now.lines );
	base::json_put ( result, "show", what );
	base::json_put ( result, "rows", static_cast < double > ( workbench::timeline_now.lines.count ( ) ) );

	return true;
}

bool studio::view_reveal ( const base::json& args, base::json& result, base::writer& error ) {
	return reveal_with ( base::json_text ( args, "show", "all" ), result, error );
}

bool studio::reveal_position ( const base::json& args, base::json& result, base::writer& error ) {
	return reveal_with ( "position", result, error );
}

bool studio::reveal_scale ( const base::json& args, base::json& result, base::writer& error ) {
	return reveal_with ( "scale", result, error );
}

bool studio::reveal_rotation ( const base::json& args, base::json& result, base::writer& error ) {
	return reveal_with ( "rotation", result, error );
}

bool studio::reveal_opacity ( const base::json& args, base::json& result, base::writer& error ) {
	return reveal_with ( "opacity", result, error );
}

bool studio::reveal_anchor ( const base::json& args, base::json& result, base::writer& error ) {
	return reveal_with ( "anchor", result, error );
}

bool studio::reveal_keyed ( const base::json& args, base::json& result, base::writer& error ) {
	return reveal_with ( "keyed", result, error );
}

bool studio::reveal_effects ( const base::json& args, base::json& result, base::writer& error ) {
	return reveal_with ( "effects", result, error );
}

bool studio::reveal_masks ( const base::json& args, base::json& result, base::writer& error ) {
	return reveal_with ( "masks", result, error );
}

bool studio::view_columns ( const base::json& args, base::json& result, base::writer& error ) {
	const char* show = base::json_text ( args, "show", "" );

	if ( show [ 0 ] && !base::equal ( show, "switches" ) && !base::equal ( show, "modes" ) ) {
		error.add ( "show must be switches or modes" );

		return false;
	}

	workbench::timeline_now.modes = show [ 0 ] ? base::equal ( show, "modes" ) : !workbench::timeline_now.modes;
	base::json_put ( result, "show", workbench::timeline_now.modes ? "modes" : "switches" );

	return true;
}

void studio::view_actions_add ( ) {
	actions::with_text ( actions::registry_add ( "timeline_reveal", "Reveal properties", "View", "Opens the selected layer, or every layer when none is selected, in the timeline to show one property, the animated ones, the effects, the masks, everything or nothing.", view_reveal, false ), "show", false, "position, scale, rotation, opacity, anchor, keyed, effects, masks, all or none; all when left out" );
	actions::with_keys ( actions::registry_add ( "reveal_position", "Show position", "View", "Shows only Position for the selected layers in the timeline.", reveal_position, false ), "P" );
	actions::with_keys ( actions::registry_add ( "reveal_scale", "Show scale", "View", "Shows only Scale for the selected layers in the timeline.", reveal_scale, false ), "S" );
	actions::with_keys ( actions::registry_add ( "reveal_rotation", "Show rotation", "View", "Shows only Rotation for the selected layers in the timeline.", reveal_rotation, false ), "R" );
	actions::with_keys ( actions::registry_add ( "reveal_opacity", "Show opacity", "View", "Shows only Opacity for the selected layers in the timeline.", reveal_opacity, false ), "T" );
	actions::with_keys ( actions::registry_add ( "reveal_anchor", "Show anchor point", "View", "Shows only the anchor point for the selected layers in the timeline.", reveal_anchor, false ), "A" );
	actions::with_keys ( actions::registry_add ( "reveal_keyed", "Show animated properties", "View", "Shows every property with keyframes for the selected layers in the timeline, effect and mask settings included.", reveal_keyed, false ), "U" );
	actions::with_keys ( actions::registry_add ( "reveal_effects", "Show effects", "View", "Shows the effects and their settings for the selected layers in the timeline.", reveal_effects, false ), "E" );
	actions::with_keys ( actions::registry_add ( "reveal_masks", "Show masks", "View", "Shows the masks for the selected layers in the timeline.", reveal_masks, false ), "M" );
	actions::with_keys ( actions::with_text ( actions::registry_add ( "view_columns", "Switches or modes", "View", "Shows the layer switches or the blend mode, preserve transparency and track matte columns in the timeline.", view_columns, false ), "show", false, "switches or modes; swaps when left out" ), "F4" );
	actions::with_text ( actions::registry_add ( "view_bin_search", "Search the bin", "View", "Shows only the compositions and footage in the bin whose names contain the text, ignoring case, and lists them. Empty text shows everything.", view_bin_search, false ), "text", false, "Part of a name; leave out to show everything" );
	actions::with_keys ( actions::with_text ( actions::registry_add ( "view_theme", "Switch theme", "View", "Switches between the dark and light theme, or sets the one named.", view_theme, false ), "theme", false, "dark or light; switches when left out" ), "Ctrl+T" );
	actions::with_text ( actions::registry_add ( "view_motion", "Interface motion", "View", "Sets how much the interface animates: full, reduced or off. Steps to the next level when none is named.", view_motion, false ), "level", false, "full, reduced or off" );
	actions::with_keys ( actions::registry_add ( "view_finder", "Find anything", "View", "Opens the finder, which lists every action and runs typed commands.", view_finder, false ), "Ctrl+F" );
	actions::with_keys ( actions::registry_add ( "play_toggle", "Play or pause", "Composition", "Starts playback of the open composition from the playhead, or pauses it.", play_toggle, false ), "Space" );
	actions::with_number ( actions::registry_add ( "scope_read", "Read scopes", "Composition", "Measures a frame the way the scopes do: average, darkest and brightest level, how much is pure black or clipped, the red, green and blue averages, and the average and peak saturation with its hue.", scope_read, false ), "time", false, "Time in seconds; the playhead when left out" );
	actions::with_text ( actions::with_text ( actions::registry_add ( "inspector_open", "Open inspector list", "View", "Opens the blend mode, track matte or matte type list under its row in the inspector for the selected layer, or a property's expression editor, or closes them.", inspector_open, false ), "list", true, "blend, matte, matte_mode, expression or none" ), "property", false, "For list=expression, the property to edit, such as opacity or fx1.radius" );
	actions::with_text ( actions::registry_add ( "graph_mode", "Value or speed graph", "View", "Shows the graph editor with value curves or with speed graphs, where each keyframe's Bezier handles can be dragged.", graph_mode, false ), "mode", true, "value or speed" );
	actions::with_text ( actions::registry_add ( "timeline_tool", "Timeline tool", "Edit", "Picks what dragging a clip in the timeline does: select moves and trims, ripple trims and closes gaps, roll moves a cut, slip changes the source shown and slide moves a clip between its neighbors.", timeline_tool_pick, false ), "tool", true, "select, ripple, roll, slip or slide" );
	actions::with_text ( actions::registry_add ( "scope_view", "Choose scope", "View", "Shows the waveform, the red, green and blue parade or the vectorscope in the Scopes panel. Steps to the next one when none is named.", scope_view, false ), "scope", false, "waveform, parade or vectorscope" );
	actions::with_flag ( actions::registry_add ( "view_angles", "Multicam angles", "View", "Shows every camera of a multicam composition beside the program picture. Click one, or press its number, to cut to it at the playhead, also while playing.", view_angles, false ), "on", false, "true shows the angles, false hides them; switches when left out" );
	actions::with_flag ( actions::with_number ( actions::with_number ( actions::with_number ( actions::registry_add ( "view_timeline", "Zoom and scroll timeline", "View", "Zooms the timeline in on time and scrolls it sideways to a time or down to a layer row, the same as Ctrl+wheel, Shift+wheel, the wheel and the scroll bars.", view_timeline, false ), "zoom", false, "How far to zoom in, from 1 (the whole composition fits) to 64" ), "start", false, "Seconds to show at the left edge of the lanes" ), "row", false, "Layer row to show at the top, counting from 0" ), "fit", false, "true zooms back out so the whole composition fits" );
	actions::with_keys ( actions::with_flag ( actions::registry_add ( "view_graph", "Graph editor", "View", "Switches the timeline between layer bars and the value curves of the selected layer's animated properties.", view_graph, false ), "on", false, "true shows the curves, false the layer bars; switches when left out" ), "Shift+F3" );
	actions::registry_add ( "play_stop", "Stop playback", "Composition", "Stops playback and leaves the playhead where it is.", play_stop, false );
	actions::with_keys ( actions::with_flag ( actions::registry_add ( "play_sound", "Sound during playback", "Composition", "Turns sound during playback on or off, and reports whether the speaker is in use.", play_sound, false ), "on", false, "true plays sound, false mutes; switches when left out" ), "Ctrl+Shift+M" );
	actions::with_keys ( actions::registry_add ( "play_back", "Step back", "Composition", "Moves the playhead one frame back.", play_back, false ), "Ctrl+Left" );
	actions::with_keys ( actions::registry_add ( "play_start", "Go to start", "Composition", "Moves the playhead to the first frame.", play_start, false ), "Home" );
	actions::with_keys ( actions::registry_add ( "play_end", "Go to end", "Composition", "Moves the playhead to the last frame.", play_end, false ), "End" );
	actions::with_keys ( actions::with_flag ( actions::registry_add ( "view_help", "What can I do here?", "Help", "Shows or hides the list of things you can do with what is selected.", view_help, false ), "open", false, "true shows it, false hides it; switches when left out" ), "F1" );
	actions::action& watch = actions::registry_add ( "view_watch", "Watch mode", "View", "Shows an agent's work as it happens: its cursor moves to what it is about to change, the change is highlighted, and a strip says in plain words what it did. Off by default.", view_watch, false );

	actions::with_flag ( watch, "on", false, "true turns it on, false off; switches when nothing else is given" );
	actions::with_text ( watch, "pace", false, "slow, normal or fast" );
	actions::with_flag ( watch, "paused", false, "Hold the agent's next steps until resumed" );
	actions::with_flag ( watch, "stopped", false, "Refuse the agent's steps until allowed again" );
	actions::with_keys ( watch, "Ctrl+Shift+W" );
	actions::registry_add ( "view_state", "Interface state", "View", "Reports the workspace, theme, motion level and whether the finder is open.", view_state, false );
	actions::with_text ( actions::registry_add ( "node_graph", "Composition nodes", "Composition", "Lists a composition as a graph: each layer, the footage or composition it comes from, the composition it feeds, and its track matte and parent links.", node_graph, false ), "comp", false, "Composition name; the open one when left out" );
	actions::with_text ( actions::registry_add ( "node_view", "Node view", "Window", "Shows the open composition as connected nodes in a panel: sources on the left, layers in the middle and the composition's output on the right. Click a layer to select it, or a nested composition to open it.", node_view_show, false ), "slot", false, "left, right or bottom; bottom when left out" );
	actions::with_text ( actions::registry_add ( "view_workspace", "Go to workspace", "Window", "Shows one of the workspaces: edit, motion, color, audio, text, track or deliver.", view_workspace, false ), "name", true, "Workspace name" );
	panel_actions_add ( );
	scripts_actions_add ( );
	expression_actions_add ( );
	script_folders_actions_add ( );
	script_ui_actions_add ( );
	preview_actions_add ( );
	viewer_actions_add ( );
	info_actions_add ( );
	tracker_actions_add ( );
	brush_actions_add ( );
	shortcut_actions_add ( );
}