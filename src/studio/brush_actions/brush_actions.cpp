#include "studio/brush_actions/brush_actions.h"
#include "workbench/views/paint_view/paint_view.h"
#include "actions/registry/registry.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool studio::paint_settings ( const base::json& args, base::json& result, base::writer& error ) {
	workbench::paint_state next = workbench::paint_now;
	const char* tool = base::json_text ( args, "tool", "" );
	const char* duration = base::json_text ( args, "duration", "" );
	const char* color = base::json_text ( args, "color", "" );

	if ( tool [ 0 ] ) {
		next.tool = -1;

		for ( int32_t i = 0; i < workbench::paint_tool_count; i++ )
			if ( base::equal ( tool, workbench::paint_tool_names [ i ] ) )
				next.tool = i;

		if ( next.tool < 0 ) {
			error.add ( "tool must be brush, clone or eraser" );

			return false;
		}
	}

	if ( duration [ 0 ] ) {
		next.duration = -1;

		for ( int32_t i = 0; i < workbench::paint_duration_count; i++ )
			if ( base::equal ( duration, workbench::paint_duration_names [ i ] ) )
				next.duration = i;

		if ( next.duration < 0 ) {
			error.add ( "duration must be constant, single_frame or write_on" );

			return false;
		}
	}

	if ( color [ 0 ] ) {
		bool good = color [ 0 ] == '#' && base::length ( color ) == 7;

		for ( int32_t i = 1; good && i < 7; i++ )
			good = ( color [ i ] >= '0' && color [ i ] <= '9' ) || ( color [ i ] >= 'a' && color [ i ] <= 'f' ) || ( color [ i ] >= 'A' && color [ i ] <= 'F' );

		if ( !good ) {
			error.add ( "color must be #rrggbb" );

			return false;
		}

		next.color = base::text ( color );
	}

	next.size = static_cast < float > ( base::json_number ( args, "size", next.size ) );
	next.hardness = static_cast < float > ( base::json_number ( args, "hardness", next.hardness ) );
	next.opacity = static_cast < float > ( base::json_number ( args, "opacity", next.opacity ) );
	next.write_on = static_cast < float > ( base::json_number ( args, "write_on", next.write_on ) );
	next.clone_x = static_cast < float > ( base::json_number ( args, "clone_x", next.clone_x ) );
	next.clone_y = static_cast < float > ( base::json_number ( args, "clone_y", next.clone_y ) );

	if ( next.size < 1.0f || next.size > 500.0f || next.hardness < 0.0f || next.hardness > 100.0f || next.opacity < 0.0f || next.opacity > 100.0f || next.write_on <= 0.0f || next.write_on > 60.0f ) {
		error.add ( "size must be 1 to 500, hardness and opacity 0 to 100, write_on above 0 and up to 60 seconds" );

		return false;
	}

	workbench::paint_now = next;
	base::json_put ( result, "tool", workbench::paint_tool_names [ next.tool ] );
	base::json_put ( result, "color", workbench::paint_color ( ) );
	base::json_put ( result, "size", static_cast < double > ( next.size ) );
	base::json_put ( result, "hardness", static_cast < double > ( next.hardness ) );
	base::json_put ( result, "opacity", static_cast < double > ( next.opacity ) );
	base::json_put ( result, "duration", workbench::paint_duration_names [ next.duration ] );
	base::json_put ( result, "write_on", static_cast < double > ( next.write_on ) );
	base::json_put ( result, "clone_x", static_cast < double > ( next.clone_x ) );
	base::json_put ( result, "clone_y", static_cast < double > ( next.clone_y ) );

	return true;
}

void studio::brush_actions_add ( ) {
	actions::action& set = actions::registry_add ( "paint_settings", "Paint panel settings", "View", "Sets the Paint panel's tool, color, brush size, hardness, opacity, duration and clone offset, which the viewer's paint tool uses for the next stroke; reports them all.", paint_settings, false );

	actions::with_text ( set, "tool", false, "brush, clone or eraser" );
	actions::with_text ( set, "color", false, "Brush color as #rrggbb" );
	actions::with_number ( set, "size", false, "Brush diameter in pixels, 1 to 500" );
	actions::with_number ( set, "hardness", false, "Edge hardness, 0 to 100" );
	actions::with_number ( set, "opacity", false, "Strength, 0 to 100" );
	actions::with_text ( set, "duration", false, "constant (from the playhead on), single_frame or write_on" );
	actions::with_number ( set, "write_on", false, "Seconds a write-on stroke takes" );
	actions::with_number ( set, "clone_x", false, "Clone source offset across, in pixels" );
	actions::with_number ( set, "clone_y", false, "Clone source offset down, in pixels" );
}