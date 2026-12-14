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
#include "base/writer/writer.h"
#include "output/handoff/handoff.h"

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
		draw::surface_size ( session_now.frame, input.width, input.height );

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

	for ( int32_t i = 0; i < input.key_count; i++ )
		stage_now.keys.push ( input.keys [ i ] );

	session_now.input.key_count = 0;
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
		host::print ( each.get ( ) );
		host::print ( "\n" );
	}

	watch_now.replies.clear ( );
}

void studio::session_pace_report ( ) {
	base::writer line;
	double frames = static_cast < double > ( base::most < int64_t > ( session_now.timed, 1 ) );
	double gap = session_now.gap_total / frames;

	line.add ( "window " ).number ( session_now.frame.width ).add ( "x" ).number ( session_now.frame.height );
	line.add ( ", present " ).fixed ( session_now.show_total / static_cast < double > ( base::most < int64_t > ( session_now.frames, 1 ) ) * 1000.0, 2 ).add ( " ms" );
	line.add ( ", draw " ).fixed ( session_now.draw_total / frames * 1000.0, 2 ).add ( " ms average, " ).fixed ( session_now.draw_most * 1000.0, 2 ).add ( " ms worst" );
	line.add ( ", frame gap " ).fixed ( gap * 1000.0, 2 ).add ( " ms average (" ).fixed ( 1.0 / base::most ( gap, 0.000001 ), 0 ).add ( " fps), " ).fixed ( session_now.gap_most * 1000.0, 2 ).add ( " ms worst\n" );
	host::print ( line.get ( ) );
}

int32_t studio::session_run ( int64_t frame_limit, bool serving ) {
	if ( !draw::type_load ( ) )
		return 2;

	if ( !host::window_open ( "Slate", session_now.open_width, session_now.open_height ) )
		return 3;

	session_now.open = true;
	session_now.frame_limit = frame_limit;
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

		if ( session_now.pacing && session_now.frames > 10 ) {
			double gap = ended - session_now.last_end;

			session_now.draw_total += drawn;
			session_now.draw_most = base::most ( session_now.draw_most, drawn );
			session_now.gap_total += gap;
			session_now.gap_most = base::most ( session_now.gap_most, gap );
			session_now.timed++;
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

	if ( session_now.pacing ) {
		session_pace_report ( );

		return 0;
	}

	if ( frame_limit > 0 ) {
		base::writer line;

		host::print ( line.add ( "first frame shown " ).number ( static_cast < int64_t > ( session_now.first_shown * 1000.0 + 0.5 ) ).add ( " ms after launch against the 300 ms budget\n" ).get ( ) );
#if defined ( SLATE_RELEASE )
		quick = session_now.first_shown < 0.3;
#endif
	}

	return !shown ? 4 : quick ? 0 : 5;
}