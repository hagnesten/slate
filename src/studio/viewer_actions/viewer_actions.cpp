#include "studio/viewer_actions/viewer_actions.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/views/viewer_display/viewer_display.h"
#include "workbench/views/viewer_masks/viewer_masks.h"
#include "workbench/preview/preview.h"
#include "plugins/plugin_tools/plugin_tools.h"
#include "workbench/views/viewer_tools/viewer_tools.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

const char* const studio::viewer_resolution_names [ viewer_resolution_count ] = { "auto", "full", "half", "third", "quarter" };

void studio::viewer_report ( base::json& result ) {
	const workbench::viewer_state& now = workbench::viewer_now;

	if ( now.zoom <= 0.0f )
		base::json_put ( result, "zoom", "fit" );
	else
		base::json_put ( result, "zoom", static_cast < double > ( now.zoom ) );

	base::json_put ( result, "scale", static_cast < double > ( now.scale ) );
	base::json_put ( result, "center_x", static_cast < double > ( now.center_x ) );
	base::json_put ( result, "center_y", static_cast < double > ( now.center_y ) );
	base::json_put ( result, "resolution", viewer_resolution_names [ base::clamp ( workbench::preview_now.resolution, 0, viewer_resolution_count - 1 ) ] );
	base::json_put ( result, "channel", workbench::viewer_channel_names [ static_cast < int32_t > ( now.channel ) ] );
	base::json_put ( result, "exposure", static_cast < double > ( now.exposure ) );
	base::json_put ( result, "boundary", now.boundary );
	base::json_put ( result, "rulers", now.rulers );
	base::json_put ( result, "guides", now.guides_shown );
	base::json_put ( result, "grid", now.grid );
	base::json_put ( result, "grid_step", static_cast < double > ( now.grid_step ) );
	base::json_put ( result, "thirds", now.thirds );
	base::json_put ( result, "safe", now.safe );
	base::json_put ( result, "snap", now.snap );
	base::json_put ( result, "guides_x", static_cast < double > ( now.guides_x.count ( ) ) );
	base::json_put ( result, "guides_y", static_cast < double > ( now.guides_y.count ( ) ) );
	base::json_put ( result, "snapshot", now.snapshot.width > 0 );
	base::json_put ( result, "snapshot_shown", now.snapshot_shown );
	base::json_put ( result, "layout", static_cast < double > ( now.layout ) );
	base::json_put ( result, "pane", static_cast < double > ( now.pane + 1 ) );
	base::json_put ( result, "view", comp::look_names [ static_cast < int32_t > ( now.views [ now.pane ] ) ] );
}

bool studio::viewer_view3d ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::viewer_state& now = workbench::viewer_now;
	const char* view = base::json_text ( args, "view", "" );
	int32_t pane = now.pane;
	comp::look_kind kind = now.views [ pane ];

	if ( base::json_find ( args, "pane" ) ) {
		double wanted = base::json_number ( args, "pane", 1.0 );

		if ( wanted < 1.0 || wanted > static_cast < double > ( now.layout ) ) {
			error.add ( "pane must be from 1 to " ).number ( now.layout ).add ( ", the number of views in the layout" );

			return false;
		}

		pane = static_cast < int32_t > ( wanted ) - 1;
		kind = now.views [ pane ];
	}

	if ( view [ 0 ] && !comp::look_find ( view, kind ) ) {
		error.add ( "view must be active, front, left, top, back, right, bottom, custom1, custom2 or custom3" );

		return false;
	}

	bool orbits = base::json_find ( args, "orbit_across" ) || base::json_find ( args, "orbit_down" ) || base::json_find ( args, "distance" );

	if ( orbits && kind < comp::look_kind::CUSTOM_1 ) {
		error.add ( "orbit_across, orbit_down and distance only move custom views" );

		return false;
	}

	if ( orbits ) {
		int32_t custom = static_cast < int32_t > ( kind ) - static_cast < int32_t > ( comp::look_kind::CUSTOM_1 );
		double down = base::json_number ( args, "orbit_down", comp::look_now.orbit_down [ custom ] );
		double distance = base::json_number ( args, "distance", comp::look_now.distance [ custom ] );

		if ( down < -89.0 || down > 89.0 || distance < 0.2 || distance > 20.0 ) {
			error.add ( "orbit_down must be from -89 to 89 degrees and distance from 0.2 to 20 times the standard camera distance" );

			return false;
		}

		comp::look_now.orbit_across [ custom ] = static_cast < float > ( base::json_number ( args, "orbit_across", comp::look_now.orbit_across [ custom ] ) );
		comp::look_now.orbit_down [ custom ] = static_cast < float > ( down );
		comp::look_now.distance [ custom ] = static_cast < float > ( distance );
	}

	now.pane = pane;
	now.views [ pane ] = kind;
	viewer_report ( result );

	return true;
}

bool studio::viewer_tool ( const base::json& args, base::json& result, base::writer& error ) {
	const char* tool = base::json_text ( args, "tool", "" );

	bool keeps_brush = base::equal ( tool, "paint" );
	bool built_in = keeps_brush || workbench::viewer_tool_choose ( tool );

	if ( keeps_brush )
		workbench::viewer_now.tool = static_cast < int32_t > ( workbench::viewer_tool::PAINT );

	if ( !built_in && plugins::tool_find ( tool ) >= 0 && plugins::tool_usable ( plugins::tool_find ( tool ) ) ) {
		workbench::viewer_now.tool = workbench::viewer_tool_plugin_first + plugins::tool_find ( tool );
	} else if ( !built_in ) {
		error.add ( "tool must be select, hand, zoom, rotate, anchor, rectangle, ellipse, pen, type, brush, clone, eraser, puppet, paint or the name of a plugin tool" );

		return false;
	}

	base::json_put ( result, "tool", tool );

	return true;
}

bool studio::viewer_tool_key ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = actions::registry_running ? actions::registry_running->name : "";
	const char* tool = base::starts ( name, "viewer_tool_" ) ? name + 12 : "";

	if ( base::equal ( tool, "shape" ) )
		tool = "rectangle";

	if ( !workbench::viewer_tool_choose ( tool ) ) {
		error.add ( "no viewer tool named " ).add ( tool );

		return false;
	}

	base::json_put ( result, "tool", tool );

	return true;
}

bool studio::viewer_tool_select ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::viewer_now.tool = static_cast < int32_t > ( workbench::viewer_tool::SELECT );
	base::json_put ( result, "tool", "select" );

	return true;
}

bool studio::viewer_tool_pen ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::viewer_now.tool = static_cast < int32_t > ( workbench::viewer_tool::PEN );
	base::json_put ( result, "tool", "pen" );

	return true;
}

bool studio::viewer_layout ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::viewer_state& now = workbench::viewer_now;
	double views = base::json_number ( args, "views", 1.0 );

	if ( views != 1.0 && views != 2.0 && views != 4.0 ) {
		error.add ( "views must be 1, 2 or 4" );

		return false;
	}

	now.layout = static_cast < int32_t > ( views );
	now.pane = base::clamp ( now.pane, 0, now.layout - 1 );
	viewer_report ( result );

	return true;
}

bool studio::viewer_front ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::viewer_now.views [ workbench::viewer_now.pane ] = comp::look_kind::FRONT;
	viewer_report ( result );

	return true;
}

bool studio::viewer_custom ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::viewer_now.views [ workbench::viewer_now.pane ] = comp::look_kind::CUSTOM_1;
	viewer_report ( result );

	return true;
}

bool studio::viewer_camera ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::viewer_now.views [ workbench::viewer_now.pane ] = comp::look_kind::ACTIVE;
	viewer_report ( result );

	return true;
}

bool studio::viewer_set ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::viewer_state& now = workbench::viewer_now;
	const char* zoom = base::json_text ( args, "zoom", "" );
	const char* resolution = base::json_text ( args, "resolution", "" );
	const char* channel = base::json_text ( args, "channel", "" );
	double number = 0.0;

	if ( zoom [ 0 ] ) {
		if ( base::equal ( zoom, "fit" ) ) {
			now.zoom = 0.0f;
		} else if ( base::equal ( zoom, "in" ) || base::equal ( zoom, "out" ) ) {
			now.zoom = workbench::viewer_zoom_next ( base::most ( now.scale, 0.001f ), base::equal ( zoom, "in" ) ? 1 : -1 );
		} else if ( base::parse_number ( zoom, number ) && number >= 1.0 && number <= 3200.0 ) {
			now.zoom = static_cast < float > ( number );
		} else {
			error.add ( "zoom must be fit, in, out or a percentage from 1 to 3200" );

			return false;
		}
	}

	if ( resolution [ 0 ] ) {
		int32_t found = -1;

		for ( int32_t i = 0; i < viewer_resolution_count; i++ )
			if ( base::equal ( resolution, viewer_resolution_names [ i ] ) )
				found = i;

		if ( found < 0 ) {
			error.add ( "resolution must be auto, full, half, third or quarter" );

			return false;
		}

		workbench::preview_now.resolution = found;
	}

	if ( channel [ 0 ] ) {
		int32_t found = -1;

		for ( int32_t i = 0; i < static_cast < int32_t > ( workbench::viewer_channel::COUNT ); i++ )
			if ( base::equal ( channel, workbench::viewer_channel_names [ i ] ) )
				found = i;

		if ( found < 0 ) {
			error.add ( "channel must be rgb, red, green, blue, alpha or straight" );

			return false;
		}

		now.channel = static_cast < workbench::viewer_channel > ( found );
	}

	if ( base::json_find ( args, "exposure" ) ) {
		double stops = base::json_number ( args, "exposure", 0.0 );

		if ( stops < -10.0 || stops > 10.0 ) {
			error.add ( "exposure must be from -10 to 10 stops" );

			return false;
		}

		now.exposure = static_cast < float > ( stops );
	}

	if ( base::json_find ( args, "grid_step" ) ) {
		double step = base::json_number ( args, "grid_step", 100.0 );

		if ( step < 1.0 || step > 10000.0 ) {
			error.add ( "grid_step must be from 1 to 10000 pixels" );

			return false;
		}

		now.grid_step = static_cast < float > ( step );
	}

	if ( base::json_find ( args, "center_x" ) )
		now.center_x = static_cast < float > ( base::json_number ( args, "center_x", now.center_x ) );

	if ( base::json_find ( args, "center_y" ) )
		now.center_y = static_cast < float > ( base::json_number ( args, "center_y", now.center_y ) );

	now.boundary = base::json_flag ( args, "boundary", now.boundary );
	now.rulers = base::json_flag ( args, "rulers", now.rulers );
	now.guides_shown = base::json_flag ( args, "guides", now.guides_shown );
	now.grid = base::json_flag ( args, "grid", now.grid );
	now.thirds = base::json_flag ( args, "thirds", now.thirds );
	now.safe = base::json_flag ( args, "safe", now.safe );
	now.snap = base::json_flag ( args, "snap", now.snap );
	viewer_report ( result );

	return true;
}

bool studio::viewer_guide ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::viewer_state& now = workbench::viewer_now;
	const char* change = base::json_text ( args, "change", "add" );
	const char* axis = base::json_text ( args, "axis", "" );
	bool across = base::equal ( axis, "y" );

	if ( base::equal ( change, "clear" ) ) {
		now.guides_x.clear ( );
		now.guides_y.clear ( );
		viewer_report ( result );

		return true;
	}

	if ( !base::equal ( axis, "x" ) && !base::equal ( axis, "y" ) ) {
		error.add ( "axis must be x (a vertical guide) or y (a horizontal guide)" );

		return false;
	}

	base::list < float >& list = across ? now.guides_y : now.guides_x;

	if ( base::equal ( change, "add" ) ) {
		if ( !base::json_find ( args, "at" ) ) {
			error.add ( "give the guide's place in composition pixels with at" );

			return false;
		}

		list.push ( static_cast < float > ( base::json_number ( args, "at", 0.0 ) ) );
	} else if ( base::equal ( change, "remove" ) ) {
		double index = base::json_number ( args, "index", 0.0 );

		if ( index < 1.0 || index > static_cast < double > ( list.count ( ) ) ) {
			error.add ( "index must be from 1 to " ).number ( list.count ( ) );

			return false;
		}

		list.remove_at ( static_cast < int32_t > ( index ) - 1 );
	} else {
		error.add ( "change must be add, remove or clear" );

		return false;
	}

	viewer_report ( result );

	return true;
}

bool studio::viewer_snapshot ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );

	if ( !open ) {
		error.add ( "no composition is open" );

		return false;
	}

	comp::compose_frame ( *open, open->time, workbench::viewer_now.snapshot );
	base::json_put ( result, "width", static_cast < double > ( workbench::viewer_now.snapshot.width ) );
	base::json_put ( result, "height", static_cast < double > ( workbench::viewer_now.snapshot.height ) );
	base::json_put ( result, "time", open->time );

	return true;
}

bool studio::viewer_snapshot_show ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::viewer_state& now = workbench::viewer_now;

	if ( now.snapshot.width <= 0 ) {
		error.add ( "take a snapshot first with viewer_snapshot" );

		return false;
	}

	now.snapshot_shown = base::json_flag ( args, "on", !now.snapshot_shown );
	viewer_report ( result );

	return true;
}

bool studio::viewer_rulers ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::viewer_now.rulers = base::json_flag ( args, "on", !workbench::viewer_now.rulers );
	viewer_report ( result );

	return true;
}

void studio::viewer_actions_add ( ) {
	actions::action& set = actions::registry_add ( "viewer_set", "Viewer options", "View", "Sets how the viewer shows the composition: zoom, where it is centered, resolution, which channel, exposure, and the rulers, guides, grid, thirds, safe margins and alpha boundary. Reports every option.", viewer_set, false );

	actions::with_text ( set, "zoom", false, "fit, in, out or a percentage such as 50, 100 or 400" );
	actions::with_number ( set, "center_x", false, "Composition pixel shown at the middle of the viewer, across" );
	actions::with_number ( set, "center_y", false, "Composition pixel shown at the middle of the viewer, down" );
	actions::with_text ( set, "resolution", false, "auto, full, half, third or quarter; auto follows the viewer size" );
	actions::with_text ( set, "channel", false, "rgb, red, green, blue, alpha or straight (colors without their transparency)" );
	actions::with_number ( set, "exposure", false, "Brighten or darken the view only, in stops from -10 to 10" );
	actions::with_flag ( set, "boundary", false, "Outline where the picture turns transparent" );
	actions::with_flag ( set, "rulers", false, "Show pixel rulers along the top and left; drag from them to make guides" );
	actions::with_flag ( set, "guides", false, "Show the guides" );
	actions::with_flag ( set, "grid", false, "Show a square grid" );
	actions::with_number ( set, "grid_step", false, "Grid spacing in composition pixels; 100 when left out" );
	actions::with_flag ( set, "thirds", false, "Show lines that divide the frame in thirds" );
	actions::with_flag ( set, "safe", false, "Show the action-safe and title-safe margins and the center" );
	actions::with_flag ( set, "snap", false, "Snap layers you move to the frame's edges and center, guides and other layers; Ctrl while dragging flips it" );

	actions::action& guide = actions::registry_add ( "viewer_guide", "Viewer guides", "View", "Adds a guide at a composition pixel, removes one or removes them all.", viewer_guide, false );

	actions::with_text ( guide, "change", false, "add, remove or clear; add when left out" );
	actions::with_text ( guide, "axis", false, "x for a vertical guide, y for a horizontal one" );
	actions::with_number ( guide, "at", false, "Place of a new guide in composition pixels" );
	actions::with_number ( guide, "index", false, "Which guide to remove, counting from 1 along its axis" );
	actions::with_keys ( actions::registry_add ( "viewer_snapshot", "Take snapshot", "View", "Keeps a full-size picture of the current frame to compare against later.", viewer_snapshot, false ), "Shift+F5" );
	actions::with_keys ( actions::with_flag ( actions::registry_add ( "viewer_snapshot_show", "Show snapshot", "View", "Shows the kept snapshot in the viewer instead of the composition, or goes back.", viewer_snapshot_show, false ), "on", false, "true shows the snapshot, false the composition; switches when left out" ), "F5" );
	actions::action& view = actions::registry_add ( "viewer_view3d", "3D view", "View", "Picks which view of the 3D scene a viewer pane shows: the active camera, the front, left, top, back, right or bottom straight on, or one of three custom views that orbit the composition's center. Only the viewer changes; renders always use the active camera.", viewer_view3d, false );

	actions::with_text ( view, "view", false, "active, front, left, top, back, right, bottom, custom1, custom2 or custom3" );
	actions::with_number ( view, "pane", false, "Which pane of a 2 or 4 view layout, counting from 1; it becomes the active pane. The active pane when left out" );
	actions::with_number ( view, "orbit_across", false, "For a custom view: degrees it is turned around the composition's center, left and right" );
	actions::with_number ( view, "orbit_down", false, "For a custom view: degrees it looks down from above (negative) or up from below, -89 to 89" );
	actions::with_number ( view, "distance", false, "For a custom view: how far away it is, as a multiple of the standard camera distance, 0.2 to 20" );
	actions::with_number ( actions::registry_add ( "viewer_layout", "Viewer layout", "View", "Splits the viewer into 1, 2 or 4 views, each with its own 3D view; click a view to make it the active one.", viewer_layout, false ), "views", true, "1, 2 or 4" );
	actions::with_text ( actions::registry_add ( "viewer_tool", "Viewer tool", "View", "Picks what a press in the viewer does: select (move, scale and rotate layers, drag mask points) or pen (draw mask points on the selected layer, add points on an outline, delete a point by clicking it), paint (drag to paint a stroke on the selected layer with the Paint panel's settings), or a tool a plugin added.", viewer_tool, false ), "tool", true, "select, pen, paint or a plugin tool's name" );
	actions::with_keys ( actions::registry_add ( "viewer_tool_select", "Selection tool", "View", "Switches the viewer to the selection tool.", viewer_tool_select, false ), "V" );
	actions::with_keys ( actions::registry_add ( "viewer_tool_pen", "Pen tool", "View", "Switches the viewer to the pen tool for drawing masks.", viewer_tool_pen, false ), "G" );
	actions::with_keys ( actions::registry_add ( "viewer_tool_hand", "Hand tool", "View", "Switches the viewer to the hand tool: dragging moves the picture around in the viewer.", viewer_tool_key, false ), "H" );
	actions::with_keys ( actions::registry_add ( "viewer_tool_zoom", "Zoom tool", "View", "Switches the viewer to the zoom tool: a click zooms in around the point, with Alt or Shift it zooms out.", viewer_tool_key, false ), "Z" );
	actions::with_keys ( actions::registry_add ( "viewer_tool_rotate", "Rotate tool", "View", "Switches the viewer to the rotate tool: dragging turns the selected layer around its anchor point.", viewer_tool_key, false ), "W" );
	actions::with_keys ( actions::registry_add ( "viewer_tool_anchor", "Anchor tool", "View", "Switches the viewer to the anchor tool: dragging moves the selected layer's anchor point while the picture stays put.", viewer_tool_key, false ), "Y" );
	actions::with_keys ( actions::registry_add ( "viewer_tool_shape", "Shape tool", "View", "Switches the viewer to the shape tool: dragging draws a new rectangle layer, Shift keeps it square.", viewer_tool_key, false ), "Q" );
	actions::registry_add ( "viewer_tool_type", "Type tool", "View", "Switches the viewer to the type tool: a click adds a text layer there.", viewer_tool_key, false );
	actions::with_keys ( actions::registry_add ( "viewer_tool_brush", "Brush tool", "View", "Switches the viewer to the brush, painting on the selected layer with the Paint panel's settings.", viewer_tool_key, false ), "Ctrl+B" );
	actions::registry_add ( "viewer_tool_puppet", "Puppet tool", "View", "Switches the viewer to the puppet tool: a click adds a pin to the selected layer, dragging a pin bends the layer.", viewer_tool_key, false );
	actions::with_keys ( actions::registry_add ( "viewer_front", "Front view", "View", "Shows the 3D scene straight from the front in the active pane.", viewer_front, false ), "F10" );
	actions::with_keys ( actions::registry_add ( "viewer_custom", "Custom view 1", "View", "Shows custom view 1 in the active pane; drag to orbit it and use the wheel to move closer.", viewer_custom, false ), "F11" );
	actions::with_keys ( actions::registry_add ( "viewer_camera", "Active camera view", "View", "Shows the scene through the active camera in the active pane.", viewer_camera, false ), "F12" );
	actions::with_keys ( actions::with_flag ( actions::registry_add ( "viewer_rulers", "Rulers", "View", "Shows or hides the viewer's pixel rulers.", viewer_rulers, false ), "on", false, "true shows them; switches when left out" ), "Ctrl+R" );
}