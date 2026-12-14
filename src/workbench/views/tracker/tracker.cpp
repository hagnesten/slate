#include "workbench/views/tracker/tracker.h"
#include "workbench/views/inspector/inspector.h"
#include "workbench/views/viewer_display/viewer_display.h"
#include "comp/project/project.h"
#include "studio/command/command.h"
#include "studio/finder/finder.h"
#include "studio/widgets/scroller/scroller.h"
#include "studio/audit/audit.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "draw/icons/icons.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/json/json.h"
#include "base/math/math.h"

workbench::tracker_state workbench::tracker_now;

bool workbench::tracker_is_track ( const comp::layer& which ) {
	return which.kind == comp::layer_kind::EMPTY && base::starts ( which.name.get ( ), "Track" ) && comp::layer_property ( which, "position" );
}

bool workbench::tracker_pick ( draw::rect canvas, const comp::composition& open ) {
	if ( !tracker_now.picking || canvas.w <= 0.0f || canvas.h <= 0.0f )
		return false;

	uint64_t id = studio::stage_id ( "tracker_pick" );

	studio::stage_mark ( id, canvas );

	if ( !studio::stage_pressed ( id, canvas ) )
		return true;

	tracker_now.x = base::round ( ( studio::stage_now.mouse.x - canvas.x ) / canvas.w * static_cast < float > ( open.width ) );
	tracker_now.y = base::round ( ( studio::stage_now.mouse.y - canvas.y ) / canvas.h * static_cast < float > ( open.height ) );
	tracker_now.point_set = true;
	tracker_now.picking = false;

	return true;
}

void workbench::tracker_overlay ( const comp::composition& open ) {
	if ( !tracker_now.point_set || open.width <= 0 )
		return;

	draw::surface& target = *studio::stage_now.target;
	draw::color tint = studio::ink ( studio::tone::ACCENT );
	draw::color soft = studio::ink ( studio::tone::ACCENT, 0.5f );
	float sizes [ 2 ] = { tracker_now.size * 0.5f, tracker_now.size * 0.5f + tracker_now.search };

	for ( int32_t k = 0; k < 2; k++ ) {
		float left = viewer_screen_x ( tracker_now.x - sizes [ k ] );
		float top = viewer_screen_y ( tracker_now.y - sizes [ k ] );
		float right = viewer_screen_x ( tracker_now.x + sizes [ k ] );
		float bottom = viewer_screen_y ( tracker_now.y + sizes [ k ] );
		draw::color shade = k == 0 ? tint : soft;

		draw::line ( target, left, top, right, top, 1.0f, shade );
		draw::line ( target, right, top, right, bottom, 1.0f, shade );
		draw::line ( target, right, bottom, left, bottom, 1.0f, shade );
		draw::line ( target, left, bottom, left, top, 1.0f, shade );
	}

	float cx = viewer_screen_x ( tracker_now.x );
	float cy = viewer_screen_y ( tracker_now.y );

	draw::line ( target, cx - studio::px ( 5.0f ), cy, cx + studio::px ( 5.0f ), cy, 1.0f, tint );
	draw::line ( target, cx, cy - studio::px ( 5.0f ), cx, cy + studio::px ( 5.0f ), 1.0f, tint );
}

void workbench::tracker_buttons ( draw::rect& area, const char* const* labels, int32_t count, const bool* usable, uint64_t id, int32_t& pressed ) {
	float tall = studio::px ( 28.0f );
	float pad = studio::px ( 12.0f );
	float gap = studio::px ( 6.0f );

	pressed = -1;

	if ( area.h < tall + gap )
		return;

	draw::rect row = studio::cut_top ( area, tall + gap );
	float wide = ( row.w - pad * 2.0f - gap * static_cast < float > ( count - 1 ) ) / static_cast < float > ( count );

	for ( int32_t i = 0; i < count; i++ ) {
		draw::rect cell { base::round ( row.x + pad + static_cast < float > ( i ) * ( wide + gap ) ), row.y, base::round ( wide ), tall };
		uint64_t cell_id = studio::stage_id ( static_cast < int64_t > ( i ), id );

		studio::stage_mark ( cell_id, cell );

		if ( studio::button ( cell_id, cell, labels [ i ], usable [ i ] ? studio::button_kind::PLAIN : studio::button_kind::QUIET ) && usable [ i ] )
			pressed = i;
	}
}

void workbench::tracker_stepper ( draw::rect& area, const char* name, float& value, float least, float most, float step, uint64_t id ) {
	float tall = studio::px ( 28.0f );
	float pad = studio::px ( 12.0f );

	if ( area.h < tall )
		return;

	draw::rect row = studio::cut_top ( area, tall );
	float button_wide = studio::px ( 28.0f );
	draw::rect plus { row.x + row.w - pad - button_wide, row.y + studio::px ( 2.0f ), button_wide, tall - studio::px ( 4.0f ) };
	draw::rect minus { plus.x - button_wide - studio::px ( 56.0f ), plus.y, button_wide, plus.h };
	base::writer shown;

	shown.number ( static_cast < int32_t > ( value ) ).add ( " px" );
	studio::label ( draw::rect { row.x + pad, row.y, minus.x - row.x - pad, row.h }, name, draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );
	studio::label ( draw::rect { minus.x + button_wide, row.y, studio::px ( 56.0f ), row.h }, shown.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK ), studio::align::CENTER );
	studio::stage_mark ( studio::stage_id ( "minus", id ), minus );
	studio::stage_mark ( studio::stage_id ( "plus", id ), plus );

	if ( studio::button ( studio::stage_id ( "minus", id ), minus, "-", studio::button_kind::PLAIN ) )
		value = base::clamp ( value - step, least, most );

	if ( studio::button ( studio::stage_id ( "plus", id ), plus, "+", studio::button_kind::PLAIN ) )
		value = base::clamp ( value + step, least, most );
}

void workbench::tracker_track ( bool backward ) {
	base::json args;

	args.kind = base::json_kind::OBJECT;
	base::json_put ( args, "x", static_cast < double > ( tracker_now.x ) );
	base::json_put ( args, "y", static_cast < double > ( tracker_now.y ) );
	base::json_put ( args, "size", static_cast < double > ( tracker_now.size ) );
	base::json_put ( args, "search", static_cast < double > ( tracker_now.search ) );
	base::json_put ( args, "direction", backward ? "backward" : "forward" );

	if ( studio::command_run ( "track_point", args ) ) {
		comp::composition* open = comp::project_comp ( comp::project_now.active );

		if ( open && !open->layers.empty ( ) && tracker_is_track ( open->layers [ 0 ] ) )
			tracker_now.track = open->layers [ 0 ].id;
	}
}

void workbench::tracker_apply ( const char* action ) {
	base::json args;
	base::writer track;
	base::writer layer;

	track.add ( "id:" ).number ( static_cast < int64_t > ( tracker_now.track ) );
	layer.add ( "id:" ).number ( static_cast < int64_t > ( tracker_now.target ) );
	args.kind = base::json_kind::OBJECT;
	base::json_put ( args, "track", track.get ( ) );
	base::json_put ( args, "layer", layer.get ( ) );
	studio::command_run ( action, args );
}

void workbench::tracker_choice ( uint64_t id, draw::rect row, const char* name, const char* value, const char* command ) {
	float pad = studio::px ( 12.0f );
	float wide = studio::button_width ( value );
	draw::rect box { row.x + row.w - pad - wide, row.y + studio::px ( 2.0f ), wide, row.h - studio::px ( 4.0f ) };

	studio::label ( draw::rect { row.x + pad, row.y, box.x - row.x - pad - studio::px ( 8.0f ), row.h }, name, draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );
	studio::stage_mark ( id, box );

	if ( studio::button ( id, box, value, studio::button_kind::PLAIN ) )
		studio::finder_type ( command );
}

void workbench::tracker_view ( draw::rect area ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	draw::rect body = studio::pane ( area, "Tracker", open ? open->name.get ( ) : nullptr, draw::icon::TRACK );

	if ( !open ) {
		studio::pane_hint ( body, "Tracker", "Opens with a composition" );

		return;
	}

	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	float room = studio::px ( 2000.0f );

	if ( studio::stage_over ( body ) && studio::stage_now.mouse.wheel != 0.0f )
		tracker_now.scroll -= studio::stage_now.mouse.wheel * studio::px ( 28.0f ) * 3.0f;

	tracker_now.scroll = base::round ( base::clamp ( tracker_now.scroll, 0.0f, base::most ( tracker_now.used - body.h, 0.0f ) ) );
	target.clip = draw::overlap ( kept, body );

	draw::rect inner { body.x, body.y - tracker_now.scroll, body.w, room };

	studio::audit_now.loose = tracker_now.used > body.h;
	tracker_body ( *open, inner );
	studio::audit_now.loose = false;
	tracker_now.used = room - inner.h;
	target.clip = kept;
	studio::scroll_bar ( studio::stage_id ( "tracker_scroll" ), body, tracker_now.used, tracker_now.scroll, studio::scroll_way::DOWN );
}

void workbench::tracker_body ( comp::composition& open_comp, draw::rect& body ) {
	draw::surface& target = *studio::stage_now.target;
	comp::composition* open = &open_comp;
	float tall = studio::px ( 28.0f );
	float pad = studio::px ( 12.0f );
	uint64_t id = studio::stage_id ( "tracker" );
	int32_t pressed = -1;
	const comp::layer* track = nullptr;
	const comp::layer* aim = nullptr;

	for ( const comp::layer& each : open->layers ) {
		if ( each.id == tracker_now.track && tracker_is_track ( each ) )
			track = &each;

		if ( each.id == tracker_now.target && !tracker_is_track ( each ) )
			aim = &each;
	}

	inspector_caption ( studio::cut_top ( body, tall ), "Track a spot" );

	if ( body.h >= tall ) {
		draw::rect row = studio::cut_top ( body, tall );
		const char* pick_label = tracker_now.picking ? "Click the picture" : "Pick";
		float pick_wide = studio::button_width ( pick_label );
		draw::rect pick { row.x + row.w - pad - pick_wide, row.y + studio::px ( 2.0f ), pick_wide, tall - studio::px ( 4.0f ) };
		base::writer where;

		if ( tracker_now.point_set )
			where.number ( static_cast < int32_t > ( tracker_now.x ) ).add ( ", " ).number ( static_cast < int32_t > ( tracker_now.y ) );
		else
			where.add ( "Not set" );

		studio::label ( draw::rect { row.x + pad, row.y, studio::px ( 80.0f ), row.h }, "Point", draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );
		studio::label ( draw::rect { row.x + pad + studio::px ( 80.0f ), row.y, pick.x - row.x - pad - studio::px ( 88.0f ), row.h }, where.get ( ), draw::type_role::NUMBERS, studio::ink ( tracker_now.point_set ? studio::tone::INK : studio::tone::INK_FAINT ) );
		studio::stage_mark ( studio::stage_id ( "pick", id ), pick );

		if ( studio::button ( studio::stage_id ( "pick", id ), pick, pick_label, tracker_now.picking ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) )
			tracker_now.picking = !tracker_now.picking;
	}

	tracker_stepper ( body, "Patch size", tracker_now.size, 4.0f, 256.0f, 4.0f, studio::stage_id ( "size", id ) );
	tracker_stepper ( body, "Search reach", tracker_now.search, 4.0f, 256.0f, 4.0f, studio::stage_id ( "search", id ) );

	const char* track_labels [ 2 ] = { "Track backward", "Track forward" };
	bool can_track [ 2 ] = { tracker_now.point_set && open->time > 0.0, tracker_now.point_set && open->time < open->duration };

	tracker_buttons ( body, track_labels, 2, can_track, studio::stage_id ( "run", id ), pressed );

	if ( pressed >= 0 ) {
		tracker_track ( pressed == 0 );

		return;
	}

	studio::cut_top ( body, studio::px ( 8.0f ) );
	studio::divider_across ( body.x, body.y, body.w );
	inspector_caption ( studio::cut_top ( body, tall ), "Tracks" );

	int32_t tracks = 0;

	for ( const comp::layer& each : open->layers ) {
		if ( !tracker_is_track ( each ) || body.h < tall )
			continue;

		const comp::property* path = comp::layer_property ( each, "position" );
		draw::rect row = studio::cut_top ( body, tall );
		uint64_t row_id = studio::stage_id ( static_cast < int64_t > ( each.id ), id );
		bool chosen = tracker_now.track == each.id;
		base::writer note;

		tracks++;
		note.number ( path->keys.count ( ) ).add ( " frames" );
		draw::fill ( target, row, studio::ink ( chosen ? studio::tone::RAISED : studio::tone::HOVER, chosen ? 1.0f : studio::stage_glow ( row_id, row ) * 0.6f ) );
		draw::icon_draw ( target, draw::icon::TRACK, row.x + pad, row.y + ( row.h - studio::px ( 16.0f ) ) * 0.5f, studio::px ( 16.0f ), studio::ink ( chosen ? studio::tone::ACCENT : studio::tone::INK_SOFT ) );

		float wide = studio::label_width ( note.get ( ), draw::type_role::NUMBERS );

		studio::label ( draw::rect { row.x + studio::px ( 40.0f ), row.y, row.w - studio::px ( 64.0f ) - wide, row.h }, each.name.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::INK ) );
		studio::label ( draw::rect { row.x, row.y, row.w - pad, row.h }, note.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_FAINT ), studio::align::RIGHT );
		studio::stage_mark ( row_id, row );

		if ( studio::stage_pressed ( row_id, row ) ) {
			tracker_now.track = each.id;
			comp::project_now.selected = each.id;
		}
	}

	if ( tracks == 0 && body.h >= tall )
		studio::label ( draw::rect { body.x + pad, studio::cut_top ( body, tall ).y, body.w - pad * 2.0f, tall }, "No tracks yet", draw::type_role::BODY, studio::ink ( studio::tone::INK_FAINT ) );

	studio::cut_top ( body, studio::px ( 8.0f ) );
	studio::divider_across ( body.x, body.y, body.w );
	inspector_caption ( studio::cut_top ( body, tall ), "Apply the track" );

	if ( body.h >= tall ) {
		draw::rect row = studio::cut_top ( body, tall );
		float next_wide = studio::button_width ( "Next layer" );
		draw::rect next { row.x + row.w - pad - next_wide, row.y + studio::px ( 2.0f ), next_wide, tall - studio::px ( 4.0f ) };

		studio::label ( draw::rect { row.x + pad, row.y, studio::px ( 80.0f ), row.h }, "Target", draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );
		studio::label ( draw::rect { row.x + pad + studio::px ( 80.0f ), row.y, next.x - row.x - pad - studio::px ( 88.0f ), row.h }, aim ? aim->name.get ( ) : "None", draw::type_role::BODY, studio::ink ( aim ? studio::tone::INK : studio::tone::INK_FAINT ) );
		studio::stage_mark ( studio::stage_id ( "next", id ), next );

		if ( studio::button ( studio::stage_id ( "next", id ), next, "Next layer", studio::button_kind::PLAIN ) ) {
			int32_t start = -1;

			for ( int32_t i = 0; i < open->layers.count ( ); i++ )
				if ( open->layers [ i ].id == tracker_now.target )
					start = i;

			for ( int32_t k = 1; k <= open->layers.count ( ); k++ ) {
				const comp::layer& each = open->layers [ ( start + k + open->layers.count ( ) ) % open->layers.count ( ) ];

				if ( !tracker_is_track ( each ) ) {
					tracker_now.target = each.id;

					break;
				}
			}
		}
	}

	const char* apply_labels [ 2 ] = { "Attach", "Stabilize" };
	bool can_apply [ 2 ] = { track && aim, track && aim };

	tracker_buttons ( body, apply_labels, 2, can_apply, studio::stage_id ( "apply", id ), pressed );

	if ( pressed >= 0 ) {
		tracker_apply ( pressed == 0 ? "track_attach" : "track_stabilize" );

		return;
	}

	studio::cut_top ( body, studio::px ( 8.0f ) );
	studio::divider_across ( body.x, body.y, body.w );
	inspector_caption ( studio::cut_top ( body, tall ), "More tools" );
	tracker_choice ( studio::stage_id ( "plane", id ), studio::cut_top ( body, tall ), "Pin onto a surface", "Plane", "track_plane corners=" );
	tracker_choice ( studio::stage_id ( "warp", id ), studio::cut_top ( body, tall ), "Smooth a shaky shot", "Warp", "stabilize_warp smoothness=" );
	tracker_choice ( studio::stage_id ( "camera", id ), studio::cut_top ( body, tall ), "Solve the camera", "Camera", "camera_track points=" );
	studio::cut_top ( body, studio::px ( 8.0f ) );
}