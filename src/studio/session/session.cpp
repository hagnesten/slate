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
	host::window_show ( session_now.frame.pixels.data ( ), session_now.frame.width, session_now.frame.height );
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

int32_t studio::session_run ( int64_t frame_limit, bool serving ) {
	if ( !draw::type_load ( ) )
		return 2;

	if ( !host::window_open ( "Slate", 1440, 900 ) )
		return 3;

	session_now.open = true;
	session_now.frame_limit = frame_limit;
	host::speaker_now.allowed = frame_limit == 0;
	host::window_now.redraw = session_draw;

	double checked = 0.0;

	while ( session_now.open ) {
		double began = host::seconds_now ( );
		bool linked = comp::footage_linked ( );
		bool idle = !motion_busy ( ) && session_now.frames > 0 && frame_limit == 0 && !serving && !linked;

		if ( linked && began - checked > 0.5 ) {
			checked = began;
			comp::footage_refresh ( );
		}

		if ( !host::window_read ( session_now.input, idle ) )
			break;

		if ( serving )
			session_serve ( );

		session_draw ( );

		if ( session_now.first_shown <= 0.0 )
			session_now.first_shown = host::seconds_now ( ) - session_now.launched;

		if ( frame_now.asked == frame_ask::MINIMIZE )
			host::window_minimize ( );

		if ( frame_now.asked == frame_ask::MAXIMIZE )
			host::window_zoom ( );

		if ( frame_now.asked == frame_ask::CLOSE || ( frame_limit > 0 && session_now.frames >= frame_limit ) )
			session_now.open = false;

		frame_now.asked = frame_ask::NONE;

		double spent = host::seconds_now ( ) - began;

		double pause = ( serving || linked ) && !motion_busy ( ) ? 1.0 / 30.0 : 1.0 / 120.0;

		if ( spent < pause )
			host::sleep_for ( pause - spent );
	}

	bool shown = frame_limit == 0 || host::window_matches ( session_now.frame.pixels.data ( ), session_now.frame.width, session_now.frame.height );

	host::speaker_close ( );
	host::window_close ( );

	bool quick = true;

	if ( frame_limit > 0 ) {
		base::writer line;

		host::print ( line.add ( "first frame shown " ).number ( static_cast < int64_t > ( session_now.first_shown * 1000.0 + 0.5 ) ).add ( " ms after launch against the 300 ms budget\n" ).get ( ) );
#if defined ( SLATE_RELEASE )
		quick = session_now.first_shown < 0.3;
#endif
	}

	return !shown ? 4 : quick ? 0 : 5;
}