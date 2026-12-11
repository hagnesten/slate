#include "studio/frame/frame.h"
#include "studio/app/app.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/tabs/tabs.h"
#include "studio/widgets/pane/pane.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "workbench/dock/dock.h"
#include "draw/strokes/strokes.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

studio::frame_state studio::frame_now;

const char* const studio::menu_names [ 9 ] = { "File", "Edit", "Composition", "Layer", "Effect", "Animation", "View", "Window", "Help" };

void studio::frame_mark ( draw::rect area ) {
	draw::surface& target = *stage_now.target;
	draw::rect board = center_in ( area, px ( 16.0f ), px ( 12.0f ) );

	draw::fill_round ( target, board, px ( 2.0f ), ink ( tone::ACCENT ) );
	draw::fill ( target, draw::rect { board.x + px ( 3.0f ), board.y + px ( 3.0f ), px ( 10.0f ), px ( 1.0f ) }, ink ( tone::ACCENT_INK ) );
	draw::fill ( target, draw::rect { board.x + px ( 3.0f ), board.y + px ( 6.0f ), px ( 6.0f ), px ( 1.0f ) }, ink ( tone::ACCENT_INK ) );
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
	draw::rect mark = cut_left ( room, px ( 40.0f ) );
	uint64_t id = stage_id ( "frame_title" );
	float tabs_wide = tabs_width ( workspace_names, workspace_count );
	float menus_wide = 0.0f;

	draw::fill ( target, bar, ink ( tone::WINDOW ) );
	frame_mark ( mark );

	for ( int32_t i = 0; i < 9; i++ )
		menus_wide += label_width ( menu_names [ i ], draw::type_role::BODY ) + px ( 16.0f );

	bool folded = menus_wide + tabs_wide + px ( 48.0f ) > room.w;
	int32_t shown = folded ? 1 : 9;

	for ( int32_t i = 0; i < shown; i++ ) {
		const char* name = folded ? "Menu" : menu_names [ i ];
		float wide = label_width ( name, draw::type_role::BODY ) + px ( 16.0f );
		draw::rect cell = cut_left ( room, wide );

		button ( stage_id ( i, id ), draw::rect { cell.x, cell.y + px ( 6.0f ), cell.w, cell.h - px ( 12.0f ) }, name, button_kind::QUIET );
	}

	float tabs_x = base::round ( bar.x + ( bar.w - tabs_wide ) * 0.5f );

	if ( tabs_x < room.x + px ( 24.0f ) )
		tabs_x = room.x + px ( 24.0f );

	if ( tabs_x + tabs_wide > room.x + room.w - px ( 24.0f ) )
		tabs_x = base::round ( room.x + room.w - px ( 24.0f ) - tabs_wide );

	draw::rect strip { tabs_x, bar.y, tabs_wide, bar.h - 1.0f };

	frame_now.active = static_cast < workspace > ( tabs ( stage_id ( "workspaces", id ), strip, workspace_names, workspace_count, static_cast < int32_t > ( frame_now.active ) ) );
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
	label ( words, "Ready", draw::type_role::BODY, ink ( tone::INK_SOFT ) );
	right.add ( workspace_names [ static_cast < int32_t > ( frame_now.active ) ] ).add ( " workspace     Slate " ).add ( version );
	label ( words, right.get ( ), draw::type_role::BODY, ink ( tone::INK_FAINT ), align::RIGHT );
}

void studio::frame_draw ( ) {
	if ( !stage_now.target )
		return;

	draw::surface& target = *stage_now.target;
	draw::rect area { 0.0f, 0.0f, static_cast < float > ( target.width ), static_cast < float > ( target.height ) };
	draw::rect title = cut_top ( area, px ( bar_title ) );
	draw::rect status = cut_bottom ( area, px ( bar_status ) );

	draw::clear ( target, ink ( tone::WINDOW ) );
	workbench::dock_draw ( frame_now.active, area );
	frame_title ( title );
	frame_status ( status );
}