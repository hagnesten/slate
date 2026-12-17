#include "studio/menus/menus.h"
#include "studio/command/command.h"
#include "studio/finder/finder.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/button/button.h"
#include "studio/stage/stage.h"
#include "studio/veil/veil.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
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

bool studio::menus_leads ( const actions::action& which ) {
	for ( const actions::action& each : actions::registry_now ) {
		if ( &each == &which )
			return true;

		if ( each.group && base::equal ( each.menu, which.menu ) && base::equal ( each.group, which.group ) )
			return false;
	}

	return true;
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

		if ( menus_now.open == i )
			menus_now.anchor = face;
	}
}

void studio::menus_draw ( draw::rect window ) {
	if ( !stage_now.target )
		return;

	bool live = menus_now.open >= 0;
	motion_value& drop = stage_motion ( stage_id ( "menus_drop" ), 0.0f );

	if ( live )
		menus_now.shown = menus_now.open;

	motion_aim ( drop, live ? 1.0f : 0.0f, motion_quick );

	float seen = motion_read ( drop );

	if ( menus_now.shown < 0 || menus_now.shown >= menus_now.count || ( !live && seen <= 0.0f ) ) {
		menus_now.shown = -1;

		if ( !live )
			menus_now.group = nullptr;

		return;
	}

	pointer real = stage_now.mouse;

	if ( !live ) {
		stage_now.mouse.inside = false;
		stage_now.mouse.pressed = false;
		stage_now.mouse.released = false;
	}

	menus_list ( window, menus_now.names [ menus_now.shown ], seen, live );
	stage_now.mouse = real;
}

void studio::menus_list ( draw::rect window, const char* name, float seen, bool live ) {
	draw::surface& target = *stage_now.target;
	uint64_t id = stage_id ( name, stage_id ( "menus_list" ) );
	float tall = px ( 28.0f );
	float pad = px ( 4.0f );
	float wide = px ( 200.0f );
	int32_t rows = 0;
	const actions::action* picked = nullptr;

	float side_wide = px ( 200.0f );
	int32_t side_rows = 0;

	for ( const actions::action& each : actions::registry_now ) {
		if ( !base::equal ( each.menu, name ) )
			continue;

		if ( each.group && menus_now.group && base::equal ( each.group, menus_now.group ) ) {
			side_wide = base::most ( side_wide, label_width ( each.title, draw::type_role::BODY ) + label_width ( each.keys ? each.keys : "", draw::type_role::BODY ) + px ( 64.0f ) );
			side_rows++;
		}

		if ( each.group && !menus_leads ( each ) )
			continue;

		wide = base::most ( wide, label_width ( each.group ? each.group : each.title, draw::type_role::BODY ) + label_width ( each.keys && !each.group ? each.keys : "", draw::type_role::BODY ) + px ( 64.0f ) );
		rows++;
	}

	float slide = live ? base::round ( ( 1.0f - seen ) * px ( 4.0f ) ) : 0.0f;
	float top = menus_now.anchor.y + menus_now.anchor.h + px ( 4.0f );
	int32_t fit = base::most ( static_cast < int32_t > ( ( window.y + window.h - top - px ( 8.0f ) - pad * 2.0f ) / tall ), 1 );
	int32_t columns = base::most ( ( rows + fit - 1 ) / fit, 1 );
	int32_t deep = ( rows + columns - 1 ) / columns;
	float column_wide = wide - pad * 2.0f;
	float gap = px ( 4.0f );
	float whole = column_wide * static_cast < float > ( columns ) + gap * static_cast < float > ( columns - 1 ) + pad * 2.0f;
	draw::rect panel = snap ( draw::rect { base::most ( base::least ( menus_now.anchor.x, window.x + window.w - whole - px ( 8.0f ) ), window.x + px ( 8.0f ) ), top - slide, whole, tall * static_cast < float > ( deep ) + pad * 2.0f } );
	draw::rect inner = draw::inset ( panel, pad );
	draw::rect side { 0.0f, 0.0f, 0.0f, 0.0f };
	int32_t index = 0;

	veil_begin ( panel, seen );
	draw::fill_round ( target, panel, px ( radius_panel ), ink ( tone::PANEL ) );
	draw::outline_round ( target, panel, px ( radius_panel ), 1.0f, ink ( tone::LINE ) );

	for ( const actions::action& each : actions::registry_now ) {
		if ( !base::equal ( each.menu, name ) || ( each.group && !menus_leads ( each ) ) )
			continue;

		draw::rect row { inner.x + ( column_wide + gap ) * static_cast < float > ( index / deep ), inner.y + tall * static_cast < float > ( index % deep ), column_wide, tall };
		draw::rect words { row.x + px ( 8.0f ), row.y, row.w - px ( 16.0f ), row.h };
		uint64_t row_id = stage_id ( index++, id );
		base::writer title;
		bool branch = each.group != nullptr;
		bool shown = branch && menus_now.group && base::equal ( each.group, menus_now.group );
		float glow = stage_glow ( row_id, row );

		if ( shown )
			menus_now.group_y = row.y;

		if ( stage_over ( row ) && stage_now.held == 0 ) {
			menus_now.group = branch ? each.group : nullptr;
			menus_now.group_y = row.y;
		}

		title.add ( branch ? each.group : each.title ).add ( !branch && command_needs_input ( each ) ? "..." : "" );
		draw::fill_round ( target, row, px ( radius_control ), ink ( tone::HOVER, shown ? 1.0f : glow ) );
		label ( words, title.get ( ), draw::type_role::BODY, ink ( tone::INK ) );

		if ( branch )
			draw::triangle ( target, row.x + row.w - px ( 14.0f ), row.y + row.h * 0.5f - px ( 4.0f ), row.x + row.w - px ( 14.0f ), row.y + row.h * 0.5f + px ( 4.0f ), row.x + row.w - px ( 9.0f ), row.y + row.h * 0.5f, ink ( tone::INK_SOFT ) );
		else if ( each.keys )
			label ( words, each.keys, draw::type_role::BODY, ink ( tone::INK_FAINT ), align::RIGHT );

		if ( !branch && stage_pressed ( row_id, row ) )
			picked = &each;
	}

	veil_end ( seen );

	if ( menus_now.group && side_rows > 0 ) {
		float side_tall = tall * static_cast < float > ( side_rows ) + pad * 2.0f;
		float side_x = panel.x + panel.w + px ( 4.0f ) + side_wide > window.x + window.w ? panel.x - side_wide - px ( 4.0f ) : panel.x + panel.w + px ( 4.0f );
		float side_y = base::least ( menus_now.group_y - pad, window.y + window.h - side_tall - px ( 8.0f ) );
		int32_t side_index = 0;

		side = snap ( draw::rect { side_x, side_y, side_wide, side_tall } );

		draw::rect side_inner = draw::inset ( side, pad );

		veil_begin ( side, seen );
		draw::fill_round ( target, side, px ( radius_panel ), ink ( tone::PANEL ) );
		draw::outline_round ( target, side, px ( radius_panel ), 1.0f, ink ( tone::LINE ) );

		for ( const actions::action& each : actions::registry_now ) {
			if ( !base::equal ( each.menu, name ) || !each.group || !base::equal ( each.group, menus_now.group ) )
				continue;

			draw::rect row = cut_top ( side_inner, tall );
			draw::rect words { row.x + px ( 8.0f ), row.y, row.w - px ( 16.0f ), row.h };
			uint64_t row_id = stage_id ( side_index++, stage_id ( menus_now.group, id ) );
			base::writer title;

			title.add ( each.title ).add ( command_needs_input ( each ) ? "..." : "" );
			draw::fill_round ( target, row, px ( radius_control ), ink ( tone::HOVER, stage_glow ( row_id, row ) ) );
			label ( words, title.get ( ), draw::type_role::BODY, ink ( tone::INK ) );

			if ( each.keys )
				label ( words, each.keys, draw::type_role::BODY, ink ( tone::INK_FAINT ), align::RIGHT );

			if ( stage_pressed ( row_id, row ) )
				picked = &each;
		}

		veil_end ( seen );
	}

	if ( !live )
		return;

	if ( picked ) {
		base::json none;

		none.kind = base::json_kind::OBJECT;
		menus_now.open = -1;

		if ( command_needs_input ( *picked ) )
			finder_ask ( *picked );
		else
			command_run ( picked->name, none );

		return;
	}

	if ( stage_key ( host::key::ESCAPE ) || ( stage_now.mouse.pressed && !stage_over ( panel ) && !stage_over ( side ) && !stage_over ( menus_now.anchor ) ) )
		menus_now.open = -1;
}