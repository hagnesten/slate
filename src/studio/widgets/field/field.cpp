#include "studio/widgets/field/field.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "base/strings/strings.h"
#include "base/text/text.h"
#include "base/math/math.h"

const char* studio::field_get ( field_text& from ) {
	if ( from.chars.empty ( ) || from.chars.back ( ) != 0 )
		from.chars.push ( 0 );

	return from.chars.data ( );
}

void studio::field_set ( field_text& into, const char* text ) {
	into.chars.clear ( );

	for ( int32_t i = 0; text && text [ i ]; i++ )
		into.chars.push ( text [ i ] );

	into.chars.push ( 0 );
	into.caret = into.chars.count ( ) - 1;
}

int32_t studio::field_step ( const field_text& from, int32_t at, int32_t direction ) {
	int32_t size = from.chars.empty ( ) ? 0 : from.chars.count ( ) - 1;

	at += direction;

	while ( at > 0 && at < size && ( static_cast < uint8_t > ( from.chars [ at ] ) & 0xC0 ) == 0x80 )
		at += direction;

	return base::clamp ( at, 0, size );
}

bool studio::field_type ( field_text& into ) {
	bool changed = false;

	field_get ( into );

	int32_t size = into.chars.count ( ) - 1;

	into.caret = base::clamp ( into.caret, 0, size );

	for ( host::window_key& each : stage_now.keys ) {
		bool plain = !each.ctrl && !each.alt;

		if ( each.used )
			continue;

		if ( each.letter ) {
			char packed [ 8 ];
			int32_t used = base::put_code ( each.letter, packed );

			for ( int32_t i = 0; i < used; i++ ) {
				into.chars.emplace ( );

				for ( int32_t k = into.chars.count ( ) - 1; k > into.caret; k-- )
					into.chars [ k ] = into.chars [ k - 1 ];

				into.chars [ into.caret++ ] = packed [ i ];
			}

			each.used = true;
			changed = true;

			continue;
		}

		size = into.chars.count ( ) - 1;

		if ( plain && each.code == host::key::LEFT ) {
			into.caret = field_step ( into, into.caret, -1 );
		} else if ( plain && each.code == host::key::RIGHT ) {
			into.caret = field_step ( into, into.caret, 1 );
		} else if ( plain && each.code == host::key::HOME ) {
			into.caret = 0;
		} else if ( plain && each.code == host::key::END ) {
			into.caret = size;
		} else if ( plain && each.code == host::key::BACKSPACE ) {
			int32_t from = field_step ( into, into.caret, -1 );

			for ( int32_t i = into.caret; i > from; i-- )
				into.chars.remove_at ( from );

			changed = changed || from != into.caret;
			into.caret = from;
		} else if ( plain && each.code == host::key::REMOVE ) {
			int32_t to = field_step ( into, into.caret, 1 );

			for ( int32_t i = into.caret; i < to; i++ )
				into.chars.remove_at ( into.caret );

			changed = changed || to != into.caret;
		} else {
			continue;
		}

		each.used = true;
	}

	return changed;
}

bool studio::field ( uint64_t id, draw::rect area, field_text& into, const char* hint, draw::icon mark ) {
	if ( !stage_now.target )
		return false;

	draw::surface& target = *stage_now.target;
	bool focused = stage_now.focus == id;
	bool changed = false;
	float inset = px ( 8.0f );
	draw::rect words { area.x + inset, area.y, area.w - inset * 2.0f, area.h };

	if ( stage_pressed ( id, area ) ) {
		stage_now.focus = id;
		focused = true;
	}

	if ( focused )
		changed = field_type ( into );

	draw::fill_round ( target, area, px ( radius_control ), ink ( tone::SUNKEN ) );
	draw::outline_round ( target, area, px ( radius_control ), 1.0f, ink ( focused ? tone::ACCENT : tone::LINE ) );

	if ( mark != draw::icon::NONE ) {
		draw::icon_draw ( target, mark, words.x, area.y + base::floor ( ( area.h - px ( 16.0f ) ) * 0.5f ), px ( 16.0f ), ink ( tone::INK_FAINT ) );
		words.x += px ( 24.0f );
		words.w -= px ( 24.0f );
	}

	const char* shown = field_get ( into );

	if ( !shown [ 0 ] )
		label ( words, hint, draw::type_role::BODY, ink ( tone::INK_FAINT ) );
	else
		label ( words, shown, draw::type_role::BODY, ink ( tone::INK ) );

	if ( focused ) {
		base::text before ( shown, into.caret );
		float caret_x = base::round ( words.x + draw::type_measure ( before.get ( ), draw::type_role::BODY, scale_now ) );

		if ( caret_x <= words.x + words.w )
			draw::fill ( target, draw::rect { caret_x, area.y + px ( 6.0f ), 1.0f, area.h - px ( 12.0f ) }, ink ( tone::INK ) );
	}

	return changed;
}