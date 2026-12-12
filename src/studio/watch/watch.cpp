#include "studio/watch/watch.h"
#include "studio/frame/frame.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/pane/pane.h"
#include "mcp/server/server.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "draw/strokes/strokes.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

studio::watch_state studio::watch_now;

const char* const studio::watch_paces [ 3 ] = { "Slow", "Normal", "Fast" };

float studio::watch_seconds ( ) {
	return watch_now.pace == 0 ? 1.6f : watch_now.pace == 2 ? 0.35f : 0.8f;
}

void studio::watch_words ( const char* name, const base::json& args, base::writer& out ) {
	const actions::action* found = actions::registry_find ( name );
	const char* const told [ 9 ] = { "name", "text", "layer", "property", "value", "effect", "expression", "path", "comp" };
	int32_t shown = 0;

	out.add ( found ? found->title : name );

	for ( int32_t i = 0; i < 9 && shown < 3; i++ ) {
		const base::json* given = base::json_find ( args, told [ i ] );
		base::writer value;

		if ( !given )
			continue;

		if ( given->kind == base::json_kind::STRING )
			value.add ( given->string.get ( ) );
		else
			base::json_write ( *given, value );

		if ( value.size ( ) == 0 || value.size ( ) > 48 )
			continue;

		out.add ( shown == 0 ? ": " : ", " );

		if ( i >= 2 )
			out.add ( told [ i ] ).add ( " " );

		out.add ( value.get ( ) );
		shown++;
	}
}

uint64_t studio::watch_spot ( const char* name, const base::json& args ) {
	const char* comp_key = base::json_text ( args, "comp", "" );
	comp::composition* open = comp::project_find ( comp_key );
	const char* layer_key = base::json_text ( args, "layer", "" );
	comp::layer* on = open ? ( layer_key [ 0 ] ? comp::composition_find ( *open, layer_key ) : comp::composition_layer ( *open, comp::project_now.selected ) ) : nullptr;
	uint64_t views = stage_id ( "spot_view" );

	if ( base::starts ( name, "slate_" ) )
		name += 6;

	if ( base::starts ( name, "render_" ) && !base::equal ( name, "render_frame" ) && !base::equal ( name, "render_pixel" ) ) {
		frame_now.active = workspace::DELIVER;

		return stage_id ( static_cast < int64_t > ( view_kind::QUEUE ), views );
	}

	if ( frame_now.active == workspace::DELIVER && !base::starts ( name, "view_" ) && !base::starts ( name, "render_" ) )
		frame_now.active = workspace::EDIT;

	if ( base::starts ( name, "play_" ) || base::starts ( name, "render_" ) || base::equal ( name, "comp_time" ) || base::equal ( name, "comp_step" ) || base::starts ( name, "draw_" ) )
		return stage_id ( static_cast < int64_t > ( view_kind::VIEWER ), views );

	if ( base::starts ( name, "comp_" ) || base::starts ( name, "project_" ) || base::starts ( name, "footage_" ) )
		return stage_id ( static_cast < int64_t > ( view_kind::BIN ), views );

	if ( base::starts ( name, "layer_" ) )
		return on && !base::starts ( name, "layer_add" ) ? stage_id ( static_cast < int64_t > ( on->id ), stage_id ( "spot_layer" ) ) : stage_id ( static_cast < int64_t > ( view_kind::TIMELINE ), views );

	if ( base::starts ( name, "key_" ) || base::starts ( name, "property_" ) || base::starts ( name, "expression_" ) || base::starts ( name, "mask_" ) || base::starts ( name, "effect_" ) || base::starts ( name, "fx_" ) ) {
		const char* property = base::json_text ( args, "property", "" );

		if ( on && open->id == comp::project_now.active )
			comp::project_now.selected = on->id;

		return property [ 0 ] ? stage_id ( property, stage_id ( "spot_property" ) ) : stage_id ( static_cast < int64_t > ( view_kind::INSPECTOR ), views );
	}

	return 0;
}

void studio::watch_run ( const watch_call& which ) {
	base::writer reply;
	base::writer words;

	if ( mcp::server_handle ( which.line.get ( ), which.line.size, reply ) )
		watch_now.replies.push ( base::text ( reply.get ( ) ) );

	if ( which.name.empty ( ) )
		return;

	watch_words ( which.name.get ( ), which.args, words );

	if ( base::find ( reply.get ( ), "\"isError\":true" ) >= 0 )
		words.add ( " (refused)" );

	watch_now.lines.push ( base::text ( words.get ( ) ) );
	watch_now.handled++;

	if ( watch_now.lines.count ( ) > 200 )
		watch_now.lines.remove_at ( 0 );
}

void studio::watch_receive ( const char* line, int32_t size ) {
	base::json request;
	watch_call made;
	base::writer reply;

	if ( size >= 3 && static_cast < uint8_t > ( line [ 0 ] ) == 0xEF && static_cast < uint8_t > ( line [ 1 ] ) == 0xBB && static_cast < uint8_t > ( line [ 2 ] ) == 0xBF ) {
		line += 3;
		size -= 3;
	}

	made.line = base::text ( line, size );

	if ( base::json_parse ( line, size, request ) && base::equal ( base::json_text ( request, "method", "" ), "tools/call" ) ) {
		const base::json* params = base::json_find ( request, "params" );
		const base::json* args = params ? base::json_find ( *params, "arguments" ) : nullptr;

		made.name = base::text ( params ? base::json_text ( *params, "name", "" ) : "" );

		if ( args )
			made.args = *args;

		bool own = base::equal ( made.name.get ( ), "slate_view_watch" ) || base::equal ( made.name.get ( ), "view_watch" );

		if ( watch_now.stopped || own ) {
			if ( mcp::server_refuse ( line, size, own ? "Watch mode is controlled by the person using Slate, not by tools." : "The person using Slate has stopped the agent. Wait until they allow it again.", reply ) )
				watch_now.replies.push ( base::text ( reply.get ( ) ) );

			return;
		}

		if ( watch_now.on ) {
			watch_now.waiting.push ( made );

			return;
		}
	}

	if ( base::equal ( base::json_text ( request, "method", "" ), "initialize" ) ) {
		const base::json* params = base::json_find ( request, "params" );
		const base::json* client = params ? base::json_find ( *params, "clientInfo" ) : nullptr;

		if ( client )
			watch_now.who = base::text ( base::json_text ( *client, "name", "Agent" ) );
	}

	watch_run ( made );
}

bool studio::watch_step ( double now ) {
	draw::rect area;
	float seconds = watch_seconds ( );

	if ( !watch_now.on ) {
		while ( !watch_now.waiting.empty ( ) ) {
			watch_call next = watch_now.waiting [ 0 ];

			watch_now.waiting.remove_at ( 0 );
			watch_run ( next );
		}

		watch_now.phase = 0;

		return false;
	}

	if ( watch_now.stopped ) {
		while ( !watch_now.waiting.empty ( ) ) {
			base::writer reply;

			if ( mcp::server_refuse ( watch_now.waiting [ 0 ].line.get ( ), watch_now.waiting [ 0 ].line.size, "The person using Slate has stopped the agent. Wait until they allow it again.", reply ) )
				watch_now.replies.push ( base::text ( reply.get ( ) ) );

			watch_now.waiting.remove_at ( 0 );
		}

		watch_now.phase = 0;
	}

	if ( watch_now.phase == 0 && !watch_now.paused && !watch_now.waiting.empty ( ) && stage_now.target ) {
		if ( !watch_now.cursor_seen ) {
			watch_now.x = static_cast < float > ( stage_now.target->width ) * 0.5f;
			watch_now.y = static_cast < float > ( stage_now.target->height ) * 0.4f;
			watch_now.cursor_seen = true;
		}

		watch_now.spot = watch_spot ( watch_now.waiting [ 0 ].name.get ( ), watch_now.waiting [ 0 ].args );
		watch_now.from_x = watch_now.x;
		watch_now.from_y = watch_now.y;
		watch_now.phase = 1;
		watch_now.phase_began = now;
	}

	if ( watch_now.phase == 1 ) {
		float t = base::clamp ( static_cast < float > ( ( now - watch_now.phase_began ) / ( seconds * 0.6f ) ), 0.0f, 1.0f );
		float to_x = watch_now.from_x;
		float to_y = watch_now.from_y;

		if ( watch_now.spot && stage_find ( watch_now.spot, area ) && area.w > 0.0f ) {
			to_x = area.x + base::least ( area.w * 0.5f, px ( 160.0f ) );
			to_y = area.y + base::least ( area.h * 0.5f, px ( 80.0f ) );
		}

		watch_now.x = base::mix ( watch_now.from_x, to_x, ease_at ( motion_ease::IN_OUT, t ) );
		watch_now.y = base::mix ( watch_now.from_y, to_y, ease_at ( motion_ease::IN_OUT, t ) );

		if ( t >= 1.0f && !watch_now.paused ) {
			watch_call next = watch_now.waiting [ 0 ];

			watch_now.waiting.remove_at ( 0 );
			watch_run ( next );

			uint64_t after = watch_spot ( next.name.get ( ), next.args );

			if ( base::find ( next.name.get ( ), "layer_add" ) >= 0 || base::find ( next.name.get ( ), "draw_" ) >= 0 )
				after = stage_id ( static_cast < int64_t > ( comp::project_now.selected ), stage_id ( "spot_layer" ) );

			watch_now.spot = after ? after : watch_now.spot;
			watch_now.lit = now;
			watch_now.phase = 2;
			watch_now.phase_began = now;
		}
	}

	if ( watch_now.phase == 2 && now - watch_now.phase_began >= seconds * 0.4f )
		watch_now.phase = 0;

	return watch_now.phase != 0 || ( !watch_now.waiting.empty ( ) && !watch_now.paused ) || now - watch_now.lit < 1.0;
}

void studio::watch_strip ( draw::rect bar ) {
	draw::surface& target = *stage_now.target;
	uint64_t id = stage_id ( "watch_strip" );
	draw::rect room { bar.x + px ( 12.0f ), bar.y, bar.w - px ( 24.0f ), bar.h };
	draw::rect stop = cut_right ( room, button_width ( watch_now.stopped ? "Allow" : "Stop" ) );
	base::writer line;
	base::writer queue;
	motion_value& said = stage_motion ( stage_id ( "said", id ), 1.0f );

	cut_right ( room, px ( 8.0f ) );

	draw::rect hold = cut_right ( room, button_width ( watch_now.paused ? "Resume" : "Pause" ) );

	cut_right ( room, px ( 8.0f ) );

	draw::rect pace = cut_right ( room, button_width ( watch_paces [ watch_now.pace ] ) );

	cut_right ( room, px ( 16.0f ) );
	draw::fill ( target, bar, ink ( tone::PANEL ) );
	divider_across ( bar.x, bar.y, bar.w );
	draw::dot ( target, room.x + px ( 4.0f ), bar.y + bar.h * 0.5f, px ( 4.0f ), ink ( watch_now.stopped ? tone::WARN : watch_now.paused ? tone::INK_FAINT : tone::ACCENT ) );
	cut_left ( room, px ( 20.0f ) );

	if ( watch_now.said != watch_now.handled ) {
		watch_now.said = watch_now.handled;
		motion_snap ( said, 0.0f );
	}

	motion_aim ( said, 1.0f, motion_normal );

	if ( watch_now.stopped )
		line.add ( "Stopped. The agent is being told to wait." );
	else if ( watch_now.lines.empty ( ) )
		line.add ( "Watching. Nothing has happened yet." );
	else
		line.add ( watch_now.who.empty ( ) ? "Agent" : watch_now.who.get ( ) ).add ( "   " ).add ( watch_now.lines.back ( ).get ( ) );

	if ( !watch_now.waiting.empty ( ) )
		queue.number ( watch_now.waiting.count ( ) ).add ( " waiting" );

	float queue_wide = queue.size ( ) > 0 ? label_width ( queue.get ( ), draw::type_role::NUMBERS ) + px ( 12.0f ) : 0.0f;

	label ( draw::rect { room.x, room.y, room.w - queue_wide, room.h }, line.get ( ), draw::type_role::BODY, ink ( tone::INK, motion_read ( said ) ) );

	if ( queue.size ( ) > 0 )
		label ( room, queue.get ( ), draw::type_role::NUMBERS, ink ( tone::INK_FAINT ), align::RIGHT );

	if ( button ( stage_id ( "pace", id ), draw::rect { pace.x, pace.y + px ( 4.0f ), pace.w, pace.h - px ( 8.0f ) }, watch_paces [ watch_now.pace ], button_kind::PLAIN ) )
		watch_now.pace = ( watch_now.pace + 1 ) % 3;

	if ( button ( stage_id ( "hold", id ), draw::rect { hold.x, hold.y + px ( 4.0f ), hold.w, hold.h - px ( 8.0f ) }, watch_now.paused ? "Resume" : "Pause", button_kind::PLAIN ) )
		watch_now.paused = !watch_now.paused;

	if ( button ( stage_id ( "stop", id ), draw::rect { stop.x, stop.y + px ( 4.0f ), stop.w, stop.h - px ( 8.0f ) }, watch_now.stopped ? "Allow" : "Stop", button_kind::PLAIN ) )
		watch_now.stopped = !watch_now.stopped;
}

void studio::watch_overlay ( double now ) {
	draw::surface& target = *stage_now.target;
	draw::rect area;
	float age = static_cast < float > ( now - watch_now.lit );
	float x = base::round ( watch_now.x );
	float y = base::round ( watch_now.y );
	const char* who = watch_now.who.empty ( ) ? "Agent" : watch_now.who.get ( );

	if ( !watch_now.on || !watch_now.cursor_seen )
		return;

	target.clip = draw::rect { 0.0f, 0.0f, static_cast < float > ( target.width ), static_cast < float > ( target.height ) };

	if ( age >= 0.0f && age < 1.0f && watch_now.spot && stage_find ( watch_now.spot, area ) && area.w > 0.0f ) {
		float fade = 1.0f - age;

		draw::fill ( target, area, ink ( tone::ACCENT, ( area.h <= px ( 64.0f ) ? 0.12f : 0.03f ) * fade ) );
		draw::outline_round ( target, draw::inset ( area, 1.0f ), px ( radius_control ), px ( 2.0f ), ink ( tone::ACCENT, fade ) );
	}

	draw::triangle ( target, x - 1.5f, y - 3.0f, x - 1.5f, y + 20.0f, x + 5.0f, y + 15.0f, ink ( tone::ACCENT_INK ) );
	draw::triangle ( target, x - 1.5f, y - 3.0f, x + 5.0f, y + 15.0f, x + 15.0f, y + 13.5f, ink ( tone::ACCENT_INK ) );
	draw::triangle ( target, x, y, x, y + 17.0f, x + 4.5f, y + 13.0f, ink ( tone::ACCENT ) );
	draw::triangle ( target, x, y, x + 4.5f, y + 13.0f, x + 11.5f, y + 12.0f, ink ( tone::ACCENT ) );

	draw::rect tag { x + px ( 12.0f ), y + px ( 18.0f ), label_width ( who, draw::type_role::SMALL ) + px ( 12.0f ), px ( 20.0f ) };

	draw::fill_round ( target, tag, px ( radius_control ), ink ( tone::ACCENT ) );
	label ( tag, who, draw::type_role::SMALL, ink ( tone::ACCENT_INK ), align::CENTER );
}

void studio::watch_reset ( ) {
	watch_now = watch_state { };
}