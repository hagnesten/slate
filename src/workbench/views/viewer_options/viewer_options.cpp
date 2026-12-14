#include "workbench/views/viewer_options/viewer_options.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/preview/preview.h"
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

void workbench::viewer_option_flag ( const char* key, bool value ) {
	base::json args;
	base::json result;
	base::writer error;

	base::json_put ( args, key, value );
	actions::registry_call ( "viewer_set", args, result, error );
}

bool workbench::viewer_option_button ( draw::rect& strip, uint64_t id, const char* text, bool lit ) {
	float wide = studio::button_width ( text, draw::icon::NONE );
	float tall = studio::px ( 24.0f );

	if ( wide > strip.w )
		return false;

	draw::rect cell { strip.x, strip.y + base::floor ( ( strip.h - tall ) * 0.5f ), wide, tall };

	strip.x += wide + studio::px ( 4.0f );
	strip.w -= wide + studio::px ( 4.0f );

	return studio::button ( id, cell, text, lit ? studio::button_kind::PRIMARY : studio::button_kind::QUIET );
}

void workbench::viewer_options ( draw::rect strip, const comp::composition& open ) {
	viewer_state& now = viewer_now;
	uint64_t id = studio::stage_id ( "viewer_options" );
	draw::rect left { strip.x + studio::px ( 8.0f ), strip.y, strip.w - studio::px ( 16.0f ), strip.h };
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

	float wide = studio::button_width ( exposure.get ( ), draw::icon::NONE );

	if ( wide <= left.w ) {
		draw::rect cell { left.x, left.y + base::floor ( ( left.h - studio::px ( 24.0f ) ) * 0.5f ), wide, studio::px ( 24.0f ) };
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
		left.x += wide + studio::px ( 8.0f );
		left.w -= wide + studio::px ( 8.0f );
	}

	const char* toggles [ viewer_toggle_count ] = { "Rulers", "Guides", "Grid", "Thirds", "Safe", "Edges" };
	const char* keys [ viewer_toggle_count ] = { "rulers", "guides", "grid", "thirds", "safe", "boundary" };
	bool lit [ viewer_toggle_count ] = { now.rulers, now.guides_shown && ( !now.guides_x.empty ( ) || !now.guides_y.empty ( ) ), now.grid, now.thirds, now.safe, now.boundary };

	for ( int32_t i = 0; i < viewer_toggle_count; i++ )
		if ( viewer_option_button ( left, studio::stage_id ( toggles [ i ], id ), toggles [ i ], lit [ i ] ) )
			viewer_option_flag ( keys [ i ], i == 1 ? !now.guides_shown : !lit [ i ] );

	if ( viewer_option_button ( left, studio::stage_id ( "snap", id ), "Snapshot", false ) )
		viewer_option_call ( "viewer_snapshot", nullptr, nullptr );

	if ( now.snapshot.width > 0 && viewer_option_button ( left, studio::stage_id ( "show", id ), "Show snapshot", now.snapshot_shown ) )
		viewer_option_call ( "viewer_snapshot_show", nullptr, nullptr );
}