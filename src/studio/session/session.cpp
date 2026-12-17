#include "studio/session/session.h"
#include "comp/footage/footage.h"
#include "studio/frame/frame.h"
#include "studio/watch/watch.h"
#include "host/files/files.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "draw/type/type.h"
#include "host/clock/clock.h"
#include "host/speaker/speaker.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "output/handoff/handoff.h"
#include "workbench/views/timeline/timeline.h"
#include "workbench/playback/playback.h"
#include "workbench/preview/preview.h"
#include "plugins/plugin_scripts/plugin_scripts.h"
#include "comp/project/project.h"

studio::session_state studio::session_now;

host::window_zone studio::session_zone ( draw::rect area ) {
	host::window_zone zone;

	zone.x = static_cast < int32_t > ( area.x );
	zone.y = static_cast < int32_t > ( area.y );
	zone.w = static_cast < int32_t > ( area.w );
	zone.h = static_cast < int32_t > ( area.h );

	return zone;
}

void studio::session_draw ( ) {
	const host::window_input& input = session_now.input;
	pointer mouse;

	if ( input.width <= 0 || input.height <= 0 )
		return;

	if ( session_now.frame.width != input.width || session_now.frame.height != input.height )
		draw::surface_size_raw ( session_now.frame, input.width, input.height );

	if ( scale_now != input.scale ) {
		scale_set ( input.scale );
		stage_forget ( );
	}

	mouse.x = input.x;
	mouse.y = input.y;
	mouse.inside = input.inside;
	mouse.down = input.down;
	mouse.pressed = input.pressed;
	mouse.released = input.released;
	mouse.wheel = input.wheel;
	mouse.wheel_across = input.wheel_across;
	mouse.wheel_ctrl = input.wheel_ctrl;
	mouse.wheel_shift = input.wheel_shift;
	mouse.shift = input.held_shift;
	mouse.ctrl = input.held_ctrl;
	mouse.alt = input.held_alt;

	for ( int32_t i = 0; i < input.key_count; i++ )
		stage_now.keys.push ( input.keys [ i ] );

	session_now.input.key_count = 0;
	plugins::script_tick ( );
	stage_begin ( session_now.frame, mouse, host::seconds_now ( ) );
	frame_draw ( );
	host::window_drag ( session_zone ( frame_now.drag ) );

	for ( const draw::rect& area : stage_now.touched )
		if ( draw::overlap ( area, frame_now.drag ).w > 0.0f && draw::overlap ( area, frame_now.drag ).h > 0.0f )
			host::window_hole ( session_zone ( area ) );

	stage_end ( );

	double showing = host::seconds_now ( );

	host::window_show ( session_now.frame.pixels.data ( ), session_now.frame.width, session_now.frame.height );
	session_now.show_total += host::seconds_now ( ) - showing;
	session_now.frames++;
}

void studio::session_serve ( ) {
	char block [ 4096 ];

	for ( int64_t got = host::read_input_ready ( block, 4096 ); got > 0; got = host::read_input_ready ( block, 4096 ) ) {
		for ( int64_t i = 0; i < got; i++ ) {
			if ( block [ i ] != '\n' ) {
				session_now.incoming.push ( block [ i ] );

				continue;
			}

			if ( !session_now.incoming.empty ( ) && session_now.incoming.back ( ) == '\r' )
				session_now.incoming.pop ( );

			if ( !session_now.incoming.empty ( ) )
				watch_receive ( session_now.incoming.data ( ), session_now.incoming.count ( ) );

			session_now.incoming.clear ( );
		}
	}

	for ( const base::text& each : watch_now.replies ) {
		host::print_reply ( each.get ( ), base::length ( each.get ( ) ) );
		host::print_reply ( "\n", 1 );
	}

	watch_now.replies.clear ( );
}

int32_t studio::session_pace_phase ( int64_t frame ) {
	if ( frame < pace_warmup )
		return -1;

	int64_t phase = ( frame - pace_warmup ) / pace_length;

	return phase < pace_phases ? static_cast < int32_t > ( phase ) : -1;
}

void studio::session_pace_drive ( ) {
	host::window_input& input = session_now.input;
	int64_t frame = session_now.frames;
	int32_t phase = session_pace_phase ( frame );
	int32_t step = static_cast < int32_t > ( ( frame - pace_warmup ) % pace_length );
	draw::rect lanes = workbench::timeline_now.shown;
	comp::composition* open = comp::project_comp ( comp::project_now.active );

	input.wheel = 0.0f;
	input.wheel_ctrl = false;
	input.pressed = false;
	input.released = false;

	if ( phase < 0 || lanes.w <= 0.0f || lanes.h <= 0.0f )
		return;

	input.inside = true;
	input.x = lanes.x + lanes.w * 0.6f;
	input.y = lanes.y + lanes.h * 0.6f;

	if ( phase == 1 )
		input.wheel = ( step / 15 ) % 2 == 0 ? -1.0f : 1.0f;

	if ( phase == 2 ) {
		input.wheel = ( step / 15 ) % 2 == 0 ? 1.0f : -1.0f;
		input.wheel_ctrl = true;
	}

	if ( phase == 3 && open && step == 0 )
		workbench::playback_set ( true );

	if ( phase == 3 && step == pace_length - 1 )
		workbench::playback_set ( false );

	if ( phase == 4 ) {
		input.y = lanes.y + studio::px ( 40.0f );
		input.x = lanes.x + lanes.w * ( 0.35f + 0.5f * static_cast < float > ( step ) / static_cast < float > ( pace_length ) );
		input.pressed = step == 0;
		input.down = step < pace_length - 1;
		input.released = step == pace_length - 1;
	}

	if ( phase == 5 ) {
		float swing = static_cast < float > ( step % 20 ) / 20.0f;

		if ( step == 0 ) {
			session_now.pace_width = input.width;
			session_now.pace_height = input.height;
		}

		input.width = session_now.pace_width - static_cast < int32_t > ( 240.0f * swing );
		input.height = session_now.pace_height - static_cast < int32_t > ( 140.0f * swing );
	}
}

bool studio::session_pace_report ( ) {
	const char* names [ pace_phases ] = { "idle", "scroll", "zoom", "playback", "scrub", "resize" };
	double budget = 1.0 / 240.0;
	bool steady = true;

	for ( int32_t i = 0; i < pace_phases; i++ ) {
		const pace_phase& each = session_now.phases [ i ];
		base::writer line;
		double frames = static_cast < double > ( base::most ( each.frames, 1 ) );
		double gap = each.gap_total / frames;

		line.add ( names [ i ] ).add ( ": draw " ).fixed ( each.draw_total / frames * 1000.0, 2 ).add ( " ms average, " ).fixed ( each.draw_most * 1000.0, 2 ).add ( " ms worst; frame gap " ).fixed ( gap * 1000.0, 2 ).add ( " ms average (" ).fixed ( 1.0 / base::most ( gap, 0.000001 ), 0 ).add ( " fps), " ).fixed ( each.gap_most * 1000.0, 2 ).add ( " ms worst at step " ).number ( each.worst_step ).add ( ", " ).number ( each.missed ).add ( " of " ).number ( each.frames ).add ( " frames missed\n" );
		host::print ( line.get ( ) );
		steady = steady && each.missed == 0 && each.gap_most < budget * 1.25;
	}

	base::writer summary;

	summary.add ( "window " ).number ( session_now.open_width ).add ( "x" ).number ( session_now.open_height ).add ( ", present " ).fixed ( session_now.show_total / static_cast < double > ( base::most < int64_t > ( session_now.frames, 1 ) ) * 1000.0, 2 ).add ( " ms average, " ).add ( steady ? "every frame on its refresh at 240 fps\n" : "some frames missed a refresh at 240 fps\n" );
	host::print ( summary.get ( ) );

	return steady;
}

int32_t studio::session_run ( int64_t frame_limit, bool serving ) {
	if ( !draw::type_load ( ) )
		return 2;

	if ( !host::window_open ( "Slate", session_now.open_width, session_now.open_height ) )
		return 3;

	session_now.open = true;
	session_now.frame_limit = frame_limit;
	workbench::preview_now.live = frame_limit == 0 || session_now.pacing;
	output::handoff_allowed = frame_limit == 0;
	host::speaker_now.allowed = frame_limit == 0;
	host::window_now.redraw = session_draw;

	double checked = 0.0;

	while ( session_now.open ) {
		double began = host::seconds_now ( );
		bool linked = comp::footage_linked ( );
		bool rendering = output::handoff_now.active;
		bool idle = !motion_busy ( ) && session_now.frames > 0 && frame_limit == 0 && !serving && !linked && !rendering;

		if ( linked && began - checked > 0.5 ) {
			checked = began;
			comp::footage_refresh ( );
		}

		if ( !host::window_read ( session_now.input, idle ) )
			break;

		if ( session_now.pacing )
			session_pace_drive ( );

		if ( serving )
			session_serve ( );

		double drawing = host::seconds_now ( );

		session_draw ( );

		double drawn = host::seconds_now ( ) - drawing;

		if ( session_now.first_shown <= 0.0 )
			session_now.first_shown = host::seconds_now ( ) - session_now.launched;

		if ( frame_now.asked == frame_ask::MINIMIZE )
			host::window_minimize ( );

		if ( frame_now.asked == frame_ask::MAXIMIZE )
			host::window_zoom ( );

		if ( frame_now.asked == frame_ask::CLOSE || ( frame_limit > 0 && session_now.frames >= frame_limit ) )
			session_now.open = false;

		frame_now.asked = frame_ask::NONE;

		if ( motion_busy ( ) || session_now.pacing )
			host::window_vblank ( );
		else if ( serving || linked || rendering )
			host::window_wait ( rendering && !serving ? 1.0 / 30.0 : 1.0 / 60.0 );

		double ended = host::seconds_now ( );

		int32_t phase = session_now.pacing ? session_pace_phase ( session_now.frames - 1 ) : -1;

		if ( phase >= 0 ) {
			pace_phase& into = session_now.phases [ phase ];
			double gap = ended - session_now.last_end;

			into.draw_total += drawn;
			into.draw_most = base::most ( into.draw_most, drawn );
			into.gap_total += gap;
			if ( gap > into.gap_most ) {
				into.gap_most = gap;
				into.worst_step = into.frames;
			}
			into.missed += gap > 1.25 / 240.0 ? 1 : 0;
			into.frames++;
		}

		session_now.last_end = ended;
	}

	bool shown = frame_limit == 0 || host::window_matches ( session_now.frame.pixels.data ( ), session_now.frame.width, session_now.frame.height );

	host::speaker_close ( );

	if ( output::handoff_now.active ) {
		base::writer error;

		output::handoff_detach ( error );
	}

	host::window_close ( );

	bool quick = true;

	if ( session_now.pacing )
		return session_pace_report ( ) ? 0 : 6;

	if ( frame_limit > 0 ) {
		base::writer line;

		host::print ( line.add ( "first frame shown " ).number ( static_cast < int64_t > ( session_now.first_shown * 1000.0 + 0.5 ) ).add ( " ms after launch against the 300 ms budget\n" ).get ( ) );
#if defined ( SLATE_RELEASE )
		quick = session_now.first_shown < 0.3;
#endif
	}

	return !shown ? 4 : quick ? 0 : 5;
}