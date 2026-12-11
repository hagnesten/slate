#include "studio/menus/menus.h"
#include "studio/command/command.h"
#include "studio/finder/finder.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/button/button.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

studio::menus_state studio::menus_now;

const char* const studio::menu_order [ menu_room ] = { "File", "Edit", "Composition", "Layer", "Effect", "Animation", "View", "Window", "Help" };

void studio::menus_gather ( ) {
	actions::registry_fill ( );
	menus_now.count = 0;

	for ( int32_t i = 0; i < menu_room; i++ ) {
		bool used = false;

		for ( const actions::action& each : actions::registry_now )
			if ( base::equal ( each.menu, menu_order [ i ] ) )
				used = true;

		if ( used )
			menus_now.names [ menus_now.count++ ] = menu_order [ i ];
	}

	if ( menus_now.open >= menus_now.count )
		menus_now.open = -1;
}

float studio::menus_width ( ) {
	float total = 0.0f;

	for ( int32_t i = 0; i < menus_now.count; i++ )
		total += label_width ( menus_now.names [ i ], draw::type_role::BODY ) + px ( 16.0f );

	return total;
}

void studio::menus_bar ( draw::rect& room ) {
	uint64_t id = stage_id ( "menus_bar" );

	for ( int32_t i = 0; i < menus_now.count; i++ ) {
		float wide = label_width ( menus_now.names [ i ], draw::type_role::BODY ) + px ( 16.0f );
		draw::rect cell = cut_left ( room, wide );
		draw::rect face { cell.x, cell.y + px ( 6.0f ), cell.w, cell.h - px ( 12.0f ) };
		bool open = menus_now.open == i;

		if ( open )
			draw::fill_round ( *stage_now.target, face, px ( radius_control ), ink ( tone::RAISED ) );

		if ( button ( stage_id ( i, id ), face, menus_now.names [ i ], button_kind::QUIET ) )
			menus_now.open = open ? -1 : i;
		else if ( menus_now.open >= 0 && !open && stage_over ( face ) && stage_now.held == 0 )
			menus_now.open = i;

		if ( menus_now.open == i && !open )
			motion_snap ( stage_motion ( stage_id ( menus_now.names [ i ], stage_id ( "menus_list" ) ), 0.0f ), 0.0f );

		if ( menus_now.open == i )
			menus_now.anchor = face;
	}
}

void studio::menus_draw ( draw::rect window ) {
	if ( menus_now.open < 0 || !stage_now.target )
		return;

	draw::surface& target = *stage_now.target;
	const char* name = menus_now.names [ menus_now.open ];
	uint64_t id = stage_id ( name, stage_id ( "menus_list" ) );
	float tall = px ( 28.0f );
	float pad = px ( 4.0f );
	float wide = px ( 200.0f );
	int32_t rows = 0;
	const actions::action* picked = nullptr;

	for ( const actions::action& each : actions::registry_now ) {
		if ( !base::equal ( each.menu, name ) )
			continue;

		wide = base::most ( wide, label_width ( each.title, draw::type_role::BODY ) + label_width ( each.keys ? each.keys : "", draw::type_role::BODY ) + px ( 64.0f ) );
		rows++;
	}

	motion_value& drop = stage_motion ( id, 0.0f );

	motion_aim ( drop, 1.0f, motion_quick );

	float slide = base::round ( ( 1.0f - motion_read ( drop ) ) * px ( 4.0f ) );
	draw::rect panel = snap ( draw::rect { base::least ( menus_now.anchor.x, window.x + window.w - wide - px ( 8.0f ) ), menus_now.anchor.y + menus_now.anchor.h + px ( 4.0f ) - slide, wide, tall * static_cast < float > ( rows ) + pad * 2.0f } );
	draw::rect inner = draw::inset ( panel, pad );
	int32_t index = 0;

	draw::fill_round ( target, panel, px ( radius_panel ), ink ( tone::PANEL ) );
	draw::outline_round ( target, panel, px ( radius_panel ), 1.0f, ink ( tone::LINE ) );

	for ( const actions::action& each : actions::registry_now ) {
		if ( !base::equal ( each.menu, name ) )
			continue;

		draw::rect row = cut_top ( inner, tall );
		draw::rect words { row.x + px ( 8.0f ), row.y, row.w - px ( 16.0f ), row.h };
		uint64_t row_id = stage_id ( index++, id );
		base::writer title;

		title.add ( each.title ).add ( command_needs_input ( each ) ? "..." : "" );
		draw::fill_round ( target, row, px ( radius_control ), ink ( tone::HOVER, stage_glow ( row_id, row ) ) );
		label ( words, title.get ( ), draw::type_role::BODY, ink ( tone::INK ) );

		if ( each.keys )
			label ( words, each.keys, draw::type_role::BODY, ink ( tone::INK_FAINT ), align::RIGHT );

		if ( stage_pressed ( row_id, row ) )
			picked = &each;
	}

	if ( picked ) {
		base::json none;

		none.kind = base::json_kind::OBJECT;
		menus_now.open = -1;
		motion_snap ( drop, 0.0f );

		if ( command_needs_input ( *picked ) )
			finder_ask ( *picked );
		else
			command_run ( picked->name, none );

		return;
	}

	if ( stage_key ( host::key::ESCAPE ) || ( stage_now.mouse.pressed && !stage_over ( panel ) && !stage_over ( menus_now.anchor ) ) ) {
		menus_now.open = -1;
		motion_snap ( drop, 0.0f );
	}
}