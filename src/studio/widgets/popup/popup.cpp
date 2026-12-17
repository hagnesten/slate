#include "studio/widgets/popup/popup.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

studio::popup_state studio::popup_now;

void studio::popup_open ( uint64_t owner, draw::rect anchor ) {
	popup_now = popup_state ( );
	popup_now.open = true;
	popup_now.owner = owner;
	popup_now.anchor = anchor;
}

void studio::popup_group ( const char* name ) {
	popup_now.groups.push ( base::text ( name ) );
}

void studio::popup_item ( const char* text ) {
	popup_now.items.push ( base::text ( text ) );
	popup_now.item_groups.push ( popup_now.groups.count ( ) - 1 );
}

void studio::popup_close ( ) {
	popup_now.open = false;
	popup_now.group = -1;
}

bool studio::popup_take ( uint64_t owner, int32_t& item ) {
	if ( !popup_now.picked || popup_now.owner != owner )
		return false;

	item = popup_now.picked_item;
	popup_now.picked = false;

	return true;
}

int32_t studio::popup_group_size ( int32_t group ) {
	int32_t count = 0;

	for ( int32_t each : popup_now.item_groups )
		count += each == group ? 1 : 0;

	return count;
}

void studio::popup_draw ( draw::rect window ) {
	if ( !popup_now.open || !stage_now.target )
		return;

	draw::surface& target = *stage_now.target;
	uint64_t id = stage_id ( "popup_list" );
	float tall = px ( 28.0f );
	float pad = px ( 4.0f );
	float wide = px ( 200.0f );
	int32_t rows = popup_now.groups.count ( );

	for ( const base::text& each : popup_now.groups )
		wide = base::most ( wide, label_width ( each.get ( ), draw::type_role::BODY ) + px ( 48.0f ) );

	float high = tall * static_cast < float > ( rows ) + pad * 2.0f;
	float top = popup_now.anchor.y + popup_now.anchor.h + px ( 4.0f );

	if ( top + high > window.y + window.h - px ( 8.0f ) )
		top = base::most ( window.y + px ( 8.0f ), popup_now.anchor.y - high - px ( 4.0f ) );

	draw::rect panel = snap ( draw::rect { base::most ( base::least ( popup_now.anchor.x, window.x + window.w - wide - px ( 8.0f ) ), window.x + px ( 8.0f ) ), top, wide, high } );
	draw::rect inner = draw::inset ( panel, pad );
	draw::rect side { 0.0f, 0.0f, 0.0f, 0.0f };

	draw::fill_round ( target, panel, px ( radius_panel ), ink ( tone::PANEL ) );
	draw::outline_round ( target, panel, px ( radius_panel ), 1.0f, ink ( tone::LINE ) );

	for ( int32_t i = 0; i < rows; i++ ) {
		draw::rect row = cut_top ( inner, tall );
		uint64_t row_id = stage_id ( i, id );
		bool shown = popup_now.group == i;

		if ( shown )
			popup_now.group_y = row.y;

		if ( stage_over ( row ) && stage_now.held == 0 ) {
			popup_now.group = i;
			popup_now.group_y = row.y;
			shown = true;
		}

		draw::fill_round ( target, row, px ( radius_control ), ink ( tone::HOVER, shown ? 1.0f : stage_glow ( row_id, row ) ) );
		label ( draw::rect { row.x + px ( 8.0f ), row.y, row.w - px ( 28.0f ), row.h }, popup_now.groups [ i ].get ( ), draw::type_role::BODY, ink ( tone::INK ) );
		draw::triangle ( target, row.x + row.w - px ( 14.0f ), row.y + row.h * 0.5f - px ( 4.0f ), row.x + row.w - px ( 14.0f ), row.y + row.h * 0.5f + px ( 4.0f ), row.x + row.w - px ( 9.0f ), row.y + row.h * 0.5f, ink ( tone::INK_SOFT ) );
	}

	int32_t count = popup_now.group >= 0 ? popup_group_size ( popup_now.group ) : 0;

	if ( count > 0 ) {
		float column_wide = px ( 160.0f );

		for ( int32_t i = 0; i < popup_now.items.count ( ); i++ )
			if ( popup_now.item_groups [ i ] == popup_now.group )
				column_wide = base::most ( column_wide, label_width ( popup_now.items [ i ].get ( ), draw::type_role::BODY ) + px ( 24.0f ) );

		column_wide = base::least ( column_wide, px ( 460.0f ) );

		int32_t fit = base::most ( static_cast < int32_t > ( ( window.h - px ( 16.0f ) - pad * 2.0f ) / tall ), 1 );
		int32_t columns = ( count + fit - 1 ) / fit;
		int32_t deep = ( count + columns - 1 ) / columns;
		float gap = px ( 4.0f );
		float side_wide = column_wide * static_cast < float > ( columns ) + gap * static_cast < float > ( columns - 1 ) + pad * 2.0f;
		float side_tall = tall * static_cast < float > ( deep ) + pad * 2.0f;
		float side_x = panel.x + panel.w + px ( 4.0f ) + side_wide > window.x + window.w ? panel.x - side_wide - px ( 4.0f ) : panel.x + panel.w + px ( 4.0f );
		float side_y = base::most ( window.y + px ( 8.0f ), base::least ( popup_now.group_y - pad, window.y + window.h - side_tall - px ( 8.0f ) ) );
		int32_t index = 0;

		side = snap ( draw::rect { base::most ( side_x, window.x + px ( 8.0f ) ), side_y, side_wide, side_tall } );

		draw::rect side_inner = draw::inset ( side, pad );

		draw::fill_round ( target, side, px ( radius_panel ), ink ( tone::PANEL ) );
		draw::outline_round ( target, side, px ( radius_panel ), 1.0f, ink ( tone::LINE ) );

		for ( int32_t i = 0; i < popup_now.items.count ( ); i++ ) {
			if ( popup_now.item_groups [ i ] != popup_now.group )
				continue;

			draw::rect row { side_inner.x + ( column_wide + gap ) * static_cast < float > ( index / deep ), side_inner.y + tall * static_cast < float > ( index % deep ), column_wide, tall };
			uint64_t row_id = stage_id ( i, stage_id ( popup_now.group, id ) );

			index++;
			draw::fill_round ( target, row, px ( radius_control ), ink ( tone::HOVER, stage_glow ( row_id, row ) ) );
			label ( draw::rect { row.x + px ( 8.0f ), row.y, row.w - px ( 16.0f ), row.h }, popup_now.items [ i ].get ( ), draw::type_role::BODY, ink ( tone::INK ) );

			if ( stage_pressed ( row_id, row ) ) {
				popup_now.picked = true;
				popup_now.picked_item = i;
				popup_close ( );

				return;
			}
		}
	}

	if ( stage_key ( host::key::ESCAPE ) || ( stage_now.mouse.pressed && !stage_over ( panel ) && !stage_over ( side ) && !stage_over ( popup_now.anchor ) ) )
		popup_close ( );
}