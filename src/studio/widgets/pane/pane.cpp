#include "studio/widgets/pane/pane.h"
#include "studio/widgets/label/label.h"
#include "studio/audit/audit.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"

void studio::divider_across ( float x, float y, float width ) {
	if ( stage_now.target )
		draw::fill ( *stage_now.target, draw::rect { x, y, width, 1.0f }, ink ( tone::LINE ) );
}

void studio::divider_down ( float x, float y, float height ) {
	if ( stage_now.target )
		draw::fill ( *stage_now.target, draw::rect { x, y, 1.0f, height }, ink ( tone::LINE ) );
}

draw::rect studio::pane ( draw::rect area, const char* title, const char* note, draw::icon mark ) {
	if ( !stage_now.target )
		return area;

	draw::rect body = area;
	draw::rect head = cut_top ( body, px ( bar_panel ) );
	draw::rect words { head.x + px ( 12.0f ), head.y, head.w - px ( 24.0f ), head.h };

	audit_box ( head );
	draw::fill ( *stage_now.target, area, ink ( tone::PANEL ) );

	if ( mark != draw::icon::NONE ) {
		draw::icon_draw ( *stage_now.target, mark, words.x, head.y + ( head.h - px ( 16.0f ) ) * 0.5f, px ( 16.0f ), ink ( tone::INK_FAINT ) );
		words.x += px ( 24.0f );
		words.w -= px ( 24.0f );
	}

	float note_wide = note ? label_width ( note, draw::type_role::NUMBERS ) + px ( 12.0f ) : 0.0f;
	bool noted = note && words.w - note_wide >= px ( 96.0f );

	label ( draw::rect { words.x, words.y, noted ? words.w - note_wide : words.w, words.h }, title, draw::type_role::CAPTION, ink ( tone::INK_SOFT ) );

	if ( noted )
		label ( words, note, draw::type_role::NUMBERS, ink ( tone::INK_FAINT ), align::RIGHT );

	divider_across ( head.x, head.y + head.h - 1.0f, head.w );

	return body;
}

void studio::pane_hint ( draw::rect area, const char* title, const char* detail ) {
	pane_hint_in ( area, title, detail, ink ( tone::INK_SOFT ), ink ( tone::INK_FAINT ) );
}

void studio::pane_hint_in ( draw::rect area, const char* title, const char* detail, draw::color strong, draw::color soft ) {
	float line = px ( 20.0f );
	float room = area.w - px ( 32.0f );
	bool both = label_width ( detail, draw::type_role::BODY ) <= room && area.h >= line * 3.0f;

	if ( label_width ( title, draw::type_role::BODY ) > room || area.h < line * 2.0f )
		return;

	draw::rect block = center_in ( area, room, both ? line * 2.0f : line );
	draw::rect first = cut_top ( block, line );

	label ( first, title, draw::type_role::BODY, strong, align::CENTER );

	if ( both )
		label ( block, detail, draw::type_role::BODY, soft, align::CENTER );
}