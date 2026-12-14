#include "workbench/views/viewer_options/viewer_options.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/preview/preview.h"
#include "workbench/views/viewer_masks/viewer_masks.h"
#include "plugins/plugin_tools/plugin_tools.h"
#include "studio/viewer_actions/viewer_actions.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/label/label.h"
#include "actions/registry/registry.h"
#include "draw/strokes/strokes.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/json/json.h"
#include "base/math/math.h"

void workbench::viewer_option_call ( const char* action, const char* key, const char* value ) {
	base::json args;
	base::json result;
	base::writer error;

	args.kind = base::json_kind::OBJECT;

	if ( key )
		base::json_put ( args, key, value );

	actions::registry_call ( action, args, result, error );
}

void workbench::viewer_option_number ( const char* action, const char* key, double value ) {
	base::json args;
	base::json result;
	base::writer error;

	base::json_put ( args, key, value );
	actions::registry_call ( action, args, result, error );
}

void workbench::viewer_option_flag ( const char* key, bool value ) {
	base::json args;
	base::json result;
	base::writer error;

	base::json_put ( args, key, value );
	actions::registry_call ( "viewer_set", args, result, error );
}

draw::rect workbench::viewer_option_cell ( viewer_strip& strip, float wide, float gap ) {
	float tall = studio::px ( 24.0f );

	if ( strip.x + wide > strip.right && strip.x > strip.left ) {
		strip.x = strip.left;
		strip.y += strip.row;
		strip.rows++;
	}

	draw::rect cell { strip.x, strip.y + base::floor ( ( strip.row - tall ) * 0.5f ), wide, tall };

	strip.x += wide + gap;

	return cell;
}

bool workbench::viewer_option_button ( viewer_strip& strip, uint64_t id, const char* text, bool lit ) {
	draw::rect cell = viewer_option_cell ( strip, studio::button_width ( text, draw::icon::NONE ), studio::px ( 4.0f ) );

	if ( !strip.drawing )
		return false;

	return studio::button ( id, cell, text, lit ? studio::button_kind::PRIMARY : studio::button_kind::QUIET );
}

int32_t workbench::viewer_options_rows ( float width ) {
	draw::rect area { 0.0f, 0.0f, width, studio::px ( viewer_options_height ) };

	return viewer_options_lay ( area, false );
}

void workbench::viewer_options ( draw::rect strip, const comp::composition& open ) {
	viewer_options_lay ( strip, true );
}

int32_t workbench::viewer_options_lay ( draw::rect area, bool drawing ) {
	viewer_state& now = viewer_now;
	uint64_t id = studio::stage_id ( "viewer_options" );
	viewer_strip left;

	left.left = area.x + studio::px ( 8.0f );
	left.right = area.x + area.w - studio::px ( 8.0f );
	left.x = left.left;
	left.y = area.y;
	left.row = studio::px ( viewer_options_height );
	left.drawing = drawing;
	const char* resolutions [ studio::viewer_resolution_count ] = { "Auto", "Full", "Half", "Third", "Quarter" };
	const char* channels [ static_cast < int32_t > ( viewer_channel::COUNT ) ] = { "RGB", "Red", "Green", "Blue", "Alpha", "Straight" };
	base::writer zoom;
	base::writer exposure;

	if ( now.zoom <= 0.0f )
		zoom.add ( "Fit " ).number ( static_cast < int64_t > ( base::round ( now.scale * 100.0f ) ) ).add ( "%" );
	else
		zoom.fixed ( now.zoom, now.zoom == base::round ( now.zoom ) ? 0 : 1 ).add ( "%" );

	if ( viewer_option_button ( left, studio::stage_id ( "fit", id ), "Fit", now.zoom <= 0.0f ) )
		viewer_option_call ( "viewer_set", "zoom", "fit" );

	if ( viewer_option_button ( left, studio::stage_id ( "minus", id ), "-", false ) )
		viewer_option_call ( "viewer_set", "zoom", "out" );

	if ( viewer_option_button ( left, studio::stage_id ( "zoom", id ), zoom.get ( ), false ) )
		viewer_option_call ( "viewer_set", "zoom", "100" );

	if ( viewer_option_button ( left, studio::stage_id ( "plus", id ), "+", false ) )
		viewer_option_call ( "viewer_set", "zoom", "in" );

	int32_t resolution = base::clamp ( preview_now.resolution, 0, studio::viewer_resolution_count - 1 );

	if ( viewer_option_button ( left, studio::stage_id ( "resolution", id ), resolutions [ resolution ], resolution > 0 ) )
		viewer_option_call ( "viewer_set", "resolution", studio::viewer_resolution_names [ ( resolution + 1 ) % studio::viewer_resolution_count ] );

	int32_t channel = static_cast < int32_t > ( now.channel );

	if ( viewer_option_button ( left, studio::stage_id ( "channel", id ), channels [ channel ], channel > 0 ) )
		viewer_option_call ( "viewer_set", "channel", viewer_channel_names [ ( channel + 1 ) % static_cast < int32_t > ( viewer_channel::COUNT ) ] );

	exposure.add ( "Exposure " ).add ( now.exposure >= 0.0f ? "+" : "" ).fixed ( now.exposure, 1 );

	draw::rect cell = viewer_option_cell ( left, studio::button_width ( exposure.get ( ), draw::icon::NONE ), studio::px ( 8.0f ) );

	if ( drawing ) {
		uint64_t scrub = studio::stage_id ( "exposure", id );
		bool held = studio::stage_now.held == scrub;

		if ( studio::stage_drag ( scrub, cell ) ) {
			if ( held && studio::stage_now.mouse.x != now.pan_from_x ) {
				base::json args;
				base::json result;
				base::writer error;

				base::json_put ( args, "exposure", static_cast < double > ( base::clamp ( now.exposure + ( studio::stage_now.mouse.x - now.pan_from_x ) * 0.02f, -10.0f, 10.0f ) ) );
				actions::registry_call ( "viewer_set", args, result, error );
			}

			now.pan_from_x = studio::stage_now.mouse.x;
		}

		bool lit = now.exposure != 0.0f;

		draw::fill_round ( *studio::stage_now.target, cell, studio::px ( studio::radius_control ), studio::ink ( lit ? studio::tone::ACCENT : studio::tone::RAISED, lit ? 1.0f : 0.6f + 0.4f * studio::stage_glow ( scrub, cell ) ) );
		studio::label ( cell, exposure.get ( ), draw::type_role::BODY, studio::ink ( lit ? studio::tone::ACCENT_INK : studio::tone::INK ), studio::align::CENTER );
	}

	int32_t look = static_cast < int32_t > ( now.views [ now.pane ] );
	const char* layouts [ 3 ] = { "1 view", "2 views", "4 views" };
	const double layout_counts [ 3 ] = { 1.0, 2.0, 4.0 };
	int32_t layout = now.layout == 4 ? 2 : now.layout == 2 ? 1 : 0;

	bool penning = now.tool == 1;

	if ( viewer_option_button ( left, studio::stage_id ( "pen", id ), "Pen", penning ) )
		viewer_option_call ( "viewer_tool", "tool", penning ? "select" : "pen" );

	bool painting = now.tool == static_cast < int32_t > ( viewer_tool::PAINT );

	if ( viewer_option_button ( left, studio::stage_id ( "paint", id ), "Paint", painting ) )
		viewer_option_call ( "viewer_tool", "tool", painting ? "select" : "paint" );

	for ( int32_t i = 0; i < plugins::tools_now.entries.count ( ); i++ ) {
		if ( !plugins::tool_usable ( i ) )
			continue;

		bool using_tool = now.tool == viewer_tool_plugin_first + i;

		if ( viewer_option_button ( left, studio::stage_id ( static_cast < int64_t > ( i ), studio::stage_id ( "plugin_tool", id ) ), plugins::tools_now.entries [ i ].title, using_tool ) )
			viewer_option_call ( "viewer_tool", "tool", using_tool ? "select" : plugins::tools_now.entries [ i ].name );
	}

	if ( viewer_option_button ( left, studio::stage_id ( "look", id ), comp::look_titles [ look ], look > 0 ) )
		viewer_option_call ( "viewer_view3d", "view", comp::look_names [ ( look + 1 ) % comp::look_count ] );

	if ( viewer_option_button ( left, studio::stage_id ( "layout", id ), layouts [ layout ], layout > 0 ) )
		viewer_option_number ( "viewer_layout", "views", layout_counts [ ( layout + 1 ) % 3 ] );

	left.x += studio::px ( 4.0f );

	const char* toggles [ viewer_toggle_count ] = { "Snap", "Rulers", "Guides", "Grid", "Thirds", "Safe", "Edges" };
	const char* keys [ viewer_toggle_count ] = { "snap", "rulers", "guides", "grid", "thirds", "safe", "boundary" };
	bool lit [ viewer_toggle_count ] = { now.snap, now.rulers, now.guides_shown && ( !now.guides_x.empty ( ) || !now.guides_y.empty ( ) ), now.grid, now.thirds, now.safe, now.boundary };

	for ( int32_t i = 0; i < viewer_toggle_count; i++ )
		if ( viewer_option_button ( left, studio::stage_id ( toggles [ i ], id ), toggles [ i ], lit [ i ] ) )
			viewer_option_flag ( keys [ i ], i == 2 ? !now.guides_shown : !lit [ i ] );

	if ( viewer_option_button ( left, studio::stage_id ( "snap", id ), "Snapshot", false ) )
		viewer_option_call ( "viewer_snapshot", nullptr, nullptr );

	if ( now.snapshot.width > 0 && viewer_option_button ( left, studio::stage_id ( "show", id ), "Show snapshot", now.snapshot_shown ) )
		viewer_option_call ( "viewer_snapshot_show", nullptr, nullptr );

	return left.rows;
}