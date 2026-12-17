#include "studio/frame/frame.h"
#include "studio/app/app.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/rail/rail.h"
#include "studio/menus/menus.h"
#include "studio/watch/watch.h"
#include "studio/finder/finder.h"
#include "studio/tips/tips.h"
#include "studio/widgets/popup/popup.h"
#include "studio/command/command.h"
#include "comp/project/project.h"
#include "studio/widgets/pane/pane.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "workbench/dock/dock.h"
#include "workbench/playback/playback.h"
#include "output/queue/queue.h"
#include "output/handoff/handoff.h"
#include "draw/strokes/strokes.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

studio::frame_state studio::frame_now;

void studio::frame_mark ( draw::rect area ) {
	draw::surface& target = *stage_now.target;
	draw::rect board = center_in ( area, px ( 16.0f ), px ( 16.0f ) );

	float stem = board.x + px ( 7.0f );
	float head = px ( 3.0f );

	draw::fill_round ( target, draw::rect { board.x, board.y + px ( 6.0f ), px ( 9.0f ), px ( 3.0f ) }, px ( 1.0f ), ink ( tone::INK_FAINT, 0.6f ) );
	draw::fill_round ( target, draw::rect { board.x + px ( 4.0f ), board.y + px ( 11.0f ), px ( 12.0f ), px ( 3.0f ) }, px ( 1.0f ), ink ( tone::INK_FAINT ) );
	draw::fill ( target, draw::rect { stem, board.y + px ( 2.0f ), px ( 2.0f ), px ( 14.0f ) }, ink ( tone::ACCENT ) );
	draw::fill ( target, draw::rect { stem - head + px ( 1.0f ), board.y, head * 2.0f, px ( 3.0f ) }, ink ( tone::ACCENT ) );
	draw::triangle ( target, stem - head + px ( 1.0f ), board.y + px ( 3.0f ), stem + head + px ( 1.0f ), board.y + px ( 3.0f ), stem + px ( 1.0f ), board.y + px ( 6.0f ), ink ( tone::ACCENT ) );
}

studio::frame_ask studio::frame_keys ( draw::rect area ) {
	draw::surface& target = *stage_now.target;
	uint64_t id = stage_id ( "frame_keys" );
	float wide = area.w / 3.0f;
	frame_ask asked = frame_ask::NONE;
	draw::color mark = ink ( tone::INK_SOFT );

	for ( int32_t i = 0; i < 3; i++ ) {
		draw::rect key { area.x + wide * static_cast < float > ( i ), area.y, wide, area.h };
		uint64_t key_id = stage_id ( i, id );
		float cx = base::floor ( key.x + key.w * 0.5f );
		float cy = base::floor ( key.y + key.h * 0.5f );
		float half = px ( 5.0f );

		draw::fill ( target, key, ink ( tone::HOVER, stage_glow ( key_id, key ) ) );

		if ( stage_pressed ( key_id, key ) )
			asked = static_cast < frame_ask > ( i + 1 );

		if ( i == 0 )
			draw::fill ( target, draw::rect { cx - half, cy, half * 2.0f, 1.0f }, mark );

		if ( i == 1 )
			draw::outline_round ( target, draw::rect { cx - half, cy - half, half * 2.0f, half * 2.0f }, 0.0f, 1.0f, mark );

		if ( i == 2 ) {
			draw::line ( target, cx - half, cy - half, cx + half, cy + half, 1.0f, mark );
			draw::line ( target, cx - half, cy + half, cx + half, cy - half, 1.0f, mark );
		}
	}

	return asked;
}

void studio::frame_title ( draw::rect bar ) {
	draw::surface& target = *stage_now.target;
	draw::rect room = bar;
	draw::rect keys = cut_right ( room, px ( 138.0f ) );
	draw::rect mark = cut_left ( room, px ( rail_width ) );
	uint64_t id = stage_id ( "frame_title" );
	float find_least = px ( 160.0f );
	bool folded = menus_width ( ) + find_least + px ( 48.0f ) > room.w;

	draw::fill ( target, bar, ink ( tone::WINDOW ) );
	frame_mark ( mark );

	if ( folded ) {
		draw::rect cell = cut_left ( room, label_width ( "Menu", draw::type_role::BODY ) + px ( 16.0f ) );

		menus_now.open = -1;

		if ( button ( stage_id ( "menu", id ), draw::rect { cell.x, cell.y + px ( 6.0f ), cell.w, cell.h - px ( 12.0f ) }, "Menu", button_kind::QUIET ) )
			finder_open ( );
	} else {
		menus_bar ( room );
	}

	float find_wide = base::least ( px ( 320.0f ), room.w - px ( 48.0f ) );
	float find_x = base::clamp ( base::round ( bar.x + ( bar.w - find_wide ) * 0.5f ), room.x + px ( 24.0f ), base::most ( room.x + room.w - px ( 24.0f ) - find_wide, room.x + px ( 24.0f ) ) );
	draw::rect find { find_x, bar.y + px ( 6.0f ), find_wide, bar.h - px ( 12.0f ) };
	draw::rect find_words { find.x + px ( 32.0f ), find.y, find.w - px ( 40.0f ), find.h };
	uint64_t find_id = stage_id ( "find", id );

	draw::fill_round ( target, find, px ( radius_control ), ink ( tone::SUNKEN ) );
	draw::fill_round ( target, find, px ( radius_control ), ink ( tone::HOVER, stage_glow ( find_id, find ) * 0.6f ) );
	draw::outline_round ( target, find, px ( radius_control ), 1.0f, ink ( tone::LINE ) );
	draw::icon_draw ( target, draw::icon::SEARCH, find.x + px ( 8.0f ), find.y + base::floor ( ( find.h - px ( 16.0f ) ) * 0.5f ), px ( 16.0f ), ink ( tone::INK_FAINT ) );
	label ( draw::rect { find_words.x, find_words.y, find_words.w - label_width ( "Ctrl+F", draw::type_role::BODY ) - px ( 12.0f ), find_words.h }, "Find anything", draw::type_role::BODY, ink ( tone::INK_FAINT ) );
	label ( find_words, "Ctrl+F", draw::type_role::BODY, ink ( tone::INK_FAINT ), align::RIGHT );

	if ( stage_pressed ( find_id, find ) )
		finder_open ( );

	frame_now.drag = draw::rect { room.x, bar.y, room.w, bar.h };
	frame_now.asked = frame_keys ( keys );
	divider_across ( bar.x, bar.y + bar.h - 1.0f, bar.w );
}

void studio::frame_status ( draw::rect bar ) {
	draw::surface& target = *stage_now.target;
	draw::rect words { bar.x + px ( 12.0f ), bar.y + 1.0f, bar.w - px ( 24.0f ), bar.h - 1.0f };
	base::writer right;

	draw::fill ( target, bar, ink ( tone::WINDOW ) );
	divider_across ( bar.x, bar.y, bar.w );
	right.add ( comp::project_now.path.empty ( ) ? "Untitled project" : comp::project_now.path.get ( ) ).add ( comp::project_now.changes > 0 ? " (edited)" : "" ).add ( "     " ).add ( workspace_names [ static_cast < int32_t > ( frame_now.active ) ] ).add ( " workspace     Slate " ).add ( version );

	float right_wide = label_width ( right.get ( ), draw::type_role::BODY );
	int32_t known = stage_now.slots.count ( );
	motion_value& said = stage_motion ( stage_id ( "status_said" ), 1.0f );

	if ( frame_now.said != command_now.count && stage_now.slots.count ( ) == known )
		motion_snap ( said, 0.0f );

	frame_now.said = command_now.count;

	motion_aim ( said, 1.0f, motion_normal );
	label ( draw::rect { words.x, words.y, words.w - right_wide - px ( 24.0f ), words.h }, command_now.message.empty ( ) ? "Ready" : command_now.message.get ( ), draw::type_role::BODY, ink ( command_now.failed ? tone::WARN : tone::INK_SOFT, motion_read ( said ) ) );
	label ( words, right.get ( ), draw::type_role::BODY, ink ( tone::INK_FAINT ), align::RIGHT );
}

void studio::frame_draw ( ) {
	if ( !stage_now.target )
		return;

	draw::surface& target = *stage_now.target;
	draw::rect area { 0.0f, 0.0f, static_cast < float > ( target.width ), static_cast < float > ( target.height ) };
	draw::rect title = cut_top ( area, px ( bar_title ) );
	draw::rect status = cut_bottom ( area, px ( bar_status ) );

	draw::rect window { 0.0f, 0.0f, static_cast < float > ( target.width ), static_cast < float > ( target.height ) };
	pointer real = stage_now.mouse;

	theme_step ( );
	menus_gather ( );

	if ( workbench::playback_step ( motion_shared.time ) )
		motion_shared.moving++;

	if ( output::handoff_now.active )
		output::handoff_step ( );
	else if ( output::queue_step ( 1 ) )
		motion_shared.moving++;

	if ( watch_step ( motion_shared.time ) )
		motion_shared.moving++;

	draw::rect strip = cut_bottom ( area, watch_now.on ? px ( 32.0f ) : 0.0f );
	draw::rect side = cut_left ( area, px ( rail_width ) );

	if ( menus_now.open >= 0 || finder_now.open || popup_now.open ) {
		stage_now.mouse.inside = false;
		stage_now.mouse.pressed = false;
		stage_now.mouse.released = false;
	}

	draw::clear ( target, ink ( tone::WINDOW ) );
	workbench::dock_draw ( frame_now.active, area );
	frame_now.active = static_cast < workspace > ( rail ( stage_id ( "workspaces" ), side, workspace_names, workspace_icons, workspace_count, static_cast < int32_t > ( frame_now.active ) ) );
	divider_down ( side.x + side.w - 1.0f, side.y, side.h );

	if ( !finder_now.open )
		stage_now.mouse = real;

	frame_title ( title );
	frame_status ( status );

	if ( watch_now.on )
		watch_strip ( strip );

	stage_now.mouse = real;
	menus_draw ( window );
	popup_draw ( window );
	finder_draw ( window );
	tips_draw ( window );
	watch_overlay ( motion_shared.time );

	if ( !finder_now.open )
		shortcuts_run ( );
}