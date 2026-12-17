#include "studio/widgets/code_edit/code_edit.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "host/clipboard/clipboard.h"
#include "draw/type/type.h"
#include "draw/strokes/strokes.h"
#include "base/strings/strings.h"
#include "base/text/text.h"
#include "base/math/math.h"

const char* studio::code_get ( code_text& from ) {
	if ( from.chars.empty ( ) || from.chars.back ( ) != 0 )
		from.chars.push ( 0 );

	return from.chars.data ( );
}

void studio::code_set ( code_text& into, const char* text ) {
	into.chars.clear ( );

	for ( int32_t i = 0; text && text [ i ]; i++ )
		if ( text [ i ] != '\r' )
			into.chars.push ( text [ i ] );

	into.chars.push ( 0 );
	into.caret = 0;
	into.anchor = 0;
	into.goal = -1;
	into.scroll = 0.0f;
	into.across = 0.0f;
	into.marked = 0;
	into.undo.clear ( );
	into.redo.clear ( );
}

int32_t studio::code_size ( const code_text& from ) {
	return from.chars.empty ( ) ? 0 : from.chars.count ( ) - ( from.chars.back ( ) == 0 ? 1 : 0 );
}

int32_t studio::code_step_at ( const code_text& from, int32_t at, int32_t direction ) {
	int32_t size = code_size ( from );

	at += direction;

	while ( at > 0 && at < size && ( static_cast < uint8_t > ( from.chars [ at ] ) & 0xC0 ) == 0x80 )
		at += direction;

	return base::clamp ( at, 0, size );
}

int32_t studio::code_line_start ( const code_text& from, int32_t at ) {
	while ( at > 0 && from.chars [ at - 1 ] != '\n' )
		at--;

	return at;
}

int32_t studio::code_line_end ( const code_text& from, int32_t at ) {
	int32_t size = code_size ( from );

	while ( at < size && from.chars [ at ] != '\n' )
		at++;

	return at;
}

int32_t studio::code_line_of ( const code_text& from, int32_t at ) {
	int32_t line = 0;

	for ( int32_t i = 0; i < at && i < code_size ( from ); i++ )
		if ( from.chars [ i ] == '\n' )
			line++;

	return line;
}

int32_t studio::code_line_count ( const code_text& from ) {
	return code_line_of ( from, code_size ( from ) ) + 1;
}

int32_t studio::code_line_place ( const code_text& from, int32_t line ) {
	int32_t size = code_size ( from );
	int32_t at = 0;

	while ( line > 0 && at < size ) {
		if ( from.chars [ at ] == '\n' )
			line--;

		at++;
	}

	return at;
}

int32_t studio::code_column ( const code_text& from, int32_t at ) {
	int32_t column = 0;

	for ( int32_t i = code_line_start ( from, at ); i < at; i++ ) {
		if ( from.chars [ i ] == '\t' )
			column = ( column / code_tab_width + 1 ) * code_tab_width;
		else if ( ( static_cast < uint8_t > ( from.chars [ i ] ) & 0xC0 ) != 0x80 )
			column++;
	}

	return column;
}

int32_t studio::code_at_column ( const code_text& from, int32_t start, int32_t column ) {
	int32_t end = code_line_end ( from, start );
	int32_t at = start;
	int32_t now = 0;

	while ( at < end ) {
		int32_t next = from.chars [ at ] == '\t' ? ( now / code_tab_width + 1 ) * code_tab_width : now + 1;

		if ( next > column ) {
			if ( column - now > next - column )
				at = code_step_at ( from, at, 1 );

			break;
		}

		now = next;
		at = code_step_at ( from, at, 1 );
	}

	return at;
}

void studio::code_range ( const code_text& from, int32_t& low, int32_t& high ) {
	low = base::least ( from.caret, from.anchor );
	high = base::most ( from.caret, from.anchor );
}

void studio::code_remember ( code_text& into ) {
	code_step& made = into.undo.emplace ( );

	made.chars = into.chars;
	made.caret = into.caret;
	into.redo.clear ( );

	if ( into.undo.count ( ) > code_undo_most )
		into.undo.remove_at ( 0 );
}

void studio::code_restore ( code_text& into, base::list < code_step >& from, base::list < code_step >& to ) {
	if ( from.empty ( ) )
		return;

	code_step& kept = to.emplace ( );

	kept.chars = into.chars;
	kept.caret = into.caret;
	into.chars = from.back ( ).chars;
	into.caret = base::clamp ( from.back ( ).caret, 0, code_size ( into ) );
	into.anchor = into.caret;
	from.pop ( );
}

void studio::code_replace ( code_text& into, const char* text, int32_t size ) {
	int32_t low = 0;
	int32_t high = 0;

	code_get ( into );
	code_range ( into, low, high );

	base::list < char > made;
	int32_t total = code_size ( into );

	made.reserve ( total - ( high - low ) + size + 1 );

	for ( int32_t i = 0; i < low; i++ )
		made.push ( into.chars [ i ] );

	for ( int32_t i = 0; i < size; i++ )
		if ( text [ i ] != '\r' )
			made.push ( text [ i ] );

	int32_t caret = made.count ( );

	for ( int32_t i = high; i < total; i++ )
		made.push ( into.chars [ i ] );

	made.push ( 0 );
	into.chars = made;
	into.caret = caret;
	into.anchor = caret;
	into.goal = -1;
	into.marked = 0;
}

const char* studio::code_indent_unit ( int32_t language ) {
	return language == 1 ? "    " : language == 2 ? "  " : "\t";
}

void studio::code_indent_lines ( code_text& into, bool outward ) {
	int32_t low = 0;
	int32_t high = 0;
	const char* unit = code_indent_unit ( into.language );
	int32_t unit_size = base::length ( unit );

	code_range ( into, low, high );

	int32_t first = code_line_of ( into, low );
	int32_t last = code_line_of ( into, high > low && high == code_line_start ( into, high ) ? high - 1 : high );
	base::list < char > made;
	int32_t total = code_size ( into );
	int32_t line = 0;
	bool line_start = true;

	for ( int32_t i = 0; i <= total; i++ ) {
		if ( line_start && line >= first && line <= last ) {
			if ( !outward ) {
				for ( int32_t k = 0; k < unit_size; k++ )
					made.push ( unit [ k ] );
			} else {
				int32_t skip = 0;

				if ( i < total && into.chars [ i ] == '\t' )
					skip = 1;

				while ( skip == 0 && i + skip < total && skip < code_tab_width && into.chars [ i + skip ] == ' ' )
					skip++;

				i += skip;
			}
		}

		line_start = false;

		if ( i >= total )
			break;

		made.push ( into.chars [ i ] );

		if ( into.chars [ i ] == '\n' ) {
			line++;
			line_start = true;
		}
	}

	made.push ( 0 );
	into.chars = made;
	into.anchor = code_line_place ( into, first );
	into.caret = code_line_end ( into, code_line_place ( into, last ) );
	into.goal = -1;
}

bool studio::code_word_letter ( char one ) {
	return ( one >= 'a' && one <= 'z' ) || ( one >= 'A' && one <= 'Z' ) || ( one >= '0' && one <= '9' ) || one == '_' || one == '$' || static_cast < uint8_t > ( one ) >= 0x80;
}

int32_t studio::code_word_step ( const code_text& from, int32_t at, int32_t direction ) {
	int32_t size = code_size ( from );

	if ( direction < 0 ) {
		while ( at > 0 && ( from.chars [ at - 1 ] == ' ' || from.chars [ at - 1 ] == '\t' ) )
			at--;

		if ( at > 0 && code_word_letter ( from.chars [ at - 1 ] ) )
			while ( at > 0 && code_word_letter ( from.chars [ at - 1 ] ) )
				at--;
		else if ( at > 0 )
			at--;

		return at;
	}

	if ( at < size && code_word_letter ( from.chars [ at ] ) )
		while ( at < size && code_word_letter ( from.chars [ at ] ) )
			at++;
	else if ( at < size )
		at++;

	while ( at < size && ( from.chars [ at ] == ' ' || from.chars [ at ] == '\t' ) )
		at++;

	return at;
}

bool studio::code_keyword ( const char* word, int32_t size, int32_t language ) {
	const char* ssc [ 27 ] = { "let", "const", "var", "fn", "function", "return", "if", "else", "while", "for", "in", "of", "switch", "case", "default", "break", "continue", "true", "false", "null", "include", "do", "try", "catch", "finally", "throw", nullptr };
	const char* python [ 37 ] = { "False", "None", "True", "and", "as", "assert", "async", "await", "break", "class", "continue", "def", "del", "elif", "else", "except", "finally", "for", "from", "global", "if", "import", "in", "is", "lambda", "nonlocal", "not", "or", "pass", "raise", "return", "try", "while", "with", "yield", "self", nullptr };
	const char* javascript [ 41 ] = { "break", "case", "catch", "class", "const", "continue", "default", "delete", "do", "else", "extends", "false", "finally", "for", "function", "if", "in", "instanceof", "let", "new", "null", "of", "return", "static", "super", "switch", "this", "throw", "true", "try", "typeof", "undefined", "var", "void", "while", "get", "set", "async", "await", "yield", nullptr };
	const char* const* words = language == 1 ? python : language == 2 ? javascript : ssc;

	for ( int32_t i = 0; words [ i ]; i++ )
		if ( base::length ( words [ i ] ) == size && base::starts ( word, words [ i ] ) )
			return true;

	return false;
}

void studio::code_paint_line ( const char* line, int32_t size, int32_t language, bool& open_note, base::list < code_paint >& out ) {
	out.clear ( );
	out.resize ( size );

	int32_t i = 0;

	while ( i < size ) {
		if ( open_note ) {
			out [ i ] = code_paint::NOTE;

			if ( line [ i ] == '*' && i + 1 < size && line [ i + 1 ] == '/' ) {
				out [ i + 1 ] = code_paint::NOTE;
				open_note = false;
				i += 2;
			} else {
				i++;
			}

			continue;
		}

		char one = line [ i ];

		if ( ( language == 1 && one == '#' ) || ( language != 1 && one == '/' && i + 1 < size && line [ i + 1 ] == '/' ) ) {
			while ( i < size )
				out [ i++ ] = code_paint::NOTE;

			continue;
		}

		if ( language != 1 && one == '/' && i + 1 < size && line [ i + 1 ] == '*' ) {
			open_note = true;
			out [ i++ ] = code_paint::NOTE;
			out [ i++ ] = code_paint::NOTE;
			continue;
		}

		if ( one == '"' || one == '\'' || one == '`' ) {
			out [ i++ ] = code_paint::TEXT;

			while ( i < size && line [ i ] != one ) {
				if ( line [ i ] == '\\' && i + 1 < size )
					out [ i++ ] = code_paint::TEXT;

				out [ i++ ] = code_paint::TEXT;
			}

			if ( i < size )
				out [ i++ ] = code_paint::TEXT;

			continue;
		}

		if ( one >= '0' && one <= '9' && ( i == 0 || !code_word_letter ( line [ i - 1 ] ) ) ) {
			while ( i < size && ( code_word_letter ( line [ i ] ) || line [ i ] == '.' ) )
				out [ i++ ] = code_paint::NUMBER;

			continue;
		}

		if ( code_word_letter ( one ) ) {
			int32_t start = i;

			while ( i < size && code_word_letter ( line [ i ] ) )
				i++;

			bool word = code_keyword ( line + start, i - start, language ) && ( start == 0 || line [ start - 1 ] != '.' );

			for ( int32_t k = start; k < i; k++ )
				out [ k ] = word ? code_paint::WORD : code_paint::PLAIN;

			continue;
		}

		out [ i++ ] = code_paint::PLAIN;
	}
}

draw::color studio::code_ink ( code_paint which ) {
	switch ( which ) {
		case code_paint::WORD:
			return ink ( tone::ACCENT );
		case code_paint::TEXT:
			return ink ( tone::GOOD );
		case code_paint::NUMBER:
			return ink ( tone::WARN );
		case code_paint::NOTE:
			return ink ( tone::INK_FAINT );
		default:
			return ink ( tone::INK );
	}
}

bool studio::code_type ( code_text& into, int32_t page ) {
	bool changed = false;

	code_get ( into );

	for ( host::window_key& each : stage_now.keys ) {
		int32_t size = code_size ( into );
		int32_t low = 0;
		int32_t high = 0;
		bool moved = false;
		int32_t goal_keep = -1;

		if ( each.used || each.alt )
			continue;

		into.caret = base::clamp ( into.caret, 0, size );
		into.anchor = base::clamp ( into.anchor, 0, size );
		code_range ( into, low, high );

		if ( each.letter ) {
			char packed [ 8 ];
			int32_t used = base::put_code ( each.letter, packed );

			code_remember ( into );
			code_replace ( into, packed, used );
			each.used = true;
			changed = true;
			continue;
		}

		if ( each.ctrl && each.code == static_cast < host::key > ( 'A' ) ) {
			into.anchor = 0;
			into.caret = size;
		} else if ( each.ctrl && ( each.code == static_cast < host::key > ( 'C' ) || each.code == static_cast < host::key > ( 'X' ) ) ) {
			if ( high > low ) {
				base::writer copied;

				copied.add ( into.chars.data ( ) + low, high - low );
				host::clipboard_put ( copied.get ( ) );

				if ( each.code == static_cast < host::key > ( 'X' ) ) {
					code_remember ( into );
					code_replace ( into, "", 0 );
					changed = true;
				}
			}
		} else if ( each.ctrl && each.code == static_cast < host::key > ( 'V' ) ) {
			base::writer pasted;

			host::clipboard_take ( pasted );

			if ( pasted.size ( ) ) {
				code_remember ( into );
				code_replace ( into, pasted.get ( ), pasted.size ( ) );
				changed = true;
			}
		} else if ( each.ctrl && each.code == host::key::Z && !each.shift ) {
			code_restore ( into, into.undo, into.redo );
			changed = true;
		} else if ( each.ctrl && ( each.code == host::key::Y || ( each.code == host::key::Z && each.shift ) ) ) {
			code_restore ( into, into.redo, into.undo );
			changed = true;
		} else if ( each.code == host::key::ENTER && !each.ctrl ) {
			int32_t start = code_line_start ( into, low );
			int32_t lead = start;
			base::writer opened;

			while ( lead < low && ( into.chars [ lead ] == ' ' || into.chars [ lead ] == '\t' ) )
				lead++;

			opened.letter ( '\n' ).add ( into.chars.data ( ) + start, lead - start );

			int32_t before = low;

			while ( before > start && ( into.chars [ before - 1 ] == ' ' || into.chars [ before - 1 ] == '\t' ) )
				before--;

			if ( before > start && ( into.chars [ before - 1 ] == '{' || into.chars [ before - 1 ] == '[' || into.chars [ before - 1 ] == '(' || ( into.language == 1 && into.chars [ before - 1 ] == ':' ) ) )
				opened.add ( code_indent_unit ( into.language ) );

			code_remember ( into );
			code_replace ( into, opened.get ( ), opened.size ( ) );
			changed = true;
		} else if ( each.code == host::key::TAB && !each.ctrl ) {
			code_remember ( into );

			if ( each.shift || code_line_of ( into, low ) != code_line_of ( into, high ) )
				code_indent_lines ( into, each.shift );
			else
				code_replace ( into, code_indent_unit ( into.language ), base::length ( code_indent_unit ( into.language ) ) );

			changed = true;
		} else if ( each.code == host::key::BACKSPACE || each.code == host::key::REMOVE ) {
			if ( high == low ) {
				bool back = each.code == host::key::BACKSPACE;
				int32_t other = each.ctrl ? code_word_step ( into, into.caret, back ? -1 : 1 ) : code_step_at ( into, into.caret, back ? -1 : 1 );

				into.anchor = other;
			}

			code_range ( into, low, high );

			if ( high > low ) {
				code_remember ( into );
				code_replace ( into, "", 0 );
				changed = true;
			}
		} else if ( each.code == host::key::LEFT || each.code == host::key::RIGHT ) {
			int32_t direction = each.code == host::key::LEFT ? -1 : 1;

			if ( high > low && !each.shift )
				into.caret = direction < 0 ? low : high;
			else
				into.caret = each.ctrl ? code_word_step ( into, into.caret, direction ) : code_step_at ( into, into.caret, direction );

			moved = true;
		} else if ( each.code == host::key::UP || each.code == host::key::DOWN || each.code == host::key::PAGE_UP || each.code == host::key::PAGE_DOWN ) {
			int32_t lines = each.code == host::key::UP || each.code == host::key::DOWN ? 1 : base::most ( page, 1 );
			int32_t direction = each.code == host::key::UP || each.code == host::key::PAGE_UP ? -1 : 1;
			int32_t line = base::clamp ( code_line_of ( into, into.caret ) + direction * lines, 0, code_line_count ( into ) - 1 );

			goal_keep = into.goal >= 0 ? into.goal : code_column ( into, into.caret );
			into.caret = code_at_column ( into, code_line_place ( into, line ), goal_keep );
			moved = true;
		} else if ( each.code == host::key::HOME ) {
			int32_t start = code_line_start ( into, into.caret );
			int32_t lead = start;

			while ( lead < size && ( into.chars [ lead ] == ' ' || into.chars [ lead ] == '\t' ) )
				lead++;

			into.caret = each.ctrl ? 0 : into.caret == lead ? start : lead;
			moved = true;
		} else if ( each.code == host::key::END ) {
			into.caret = each.ctrl ? size : code_line_end ( into, into.caret );
			moved = true;
		} else {
			continue;
		}

		if ( moved && !each.shift )
			into.anchor = into.caret;

		into.goal = goal_keep;
		into.follow = true;
		each.used = true;
	}

	return changed;
}

bool studio::code_breaks_at ( const code_text& text, int32_t line ) {
	for ( int32_t each : text.breaks )
		if ( each == line )
			return true;

	return false;
}

void studio::code_break_toggle ( code_text& text, int32_t line ) {
	for ( int32_t i = 0; i < text.breaks.count ( ); i++ ) {
		if ( text.breaks [ i ] == line ) {
			text.breaks.remove_at ( i );
			text.toggled = line;

			return;
		}
	}

	text.breaks.push ( line );
	text.toggled = line;
}

bool studio::code_edit ( uint64_t id, draw::rect area, code_text& text ) {
	if ( !stage_now.target )
		return false;

	draw::surface& target = *stage_now.target;
	draw::rect kept = target.clip;
	float row = px ( code_row );
	float cell = draw::type_measure ( "M", draw::type_role::CODE, scale_now );
	int32_t lines = code_line_count ( text );
	int32_t digits = lines < 100 ? 2 : lines < 1000 ? 3 : lines < 10000 ? 4 : 5;
	float dots = text.breakable ? px ( 14.0f ) : 0.0f;
	float gutter = base::round ( cell * static_cast < float > ( digits ) + px ( 20.0f ) + dots );
	draw::rect inner { area.x + gutter, area.y + px ( 4.0f ), area.w - gutter - px ( 8.0f ), area.h - px ( 8.0f ) };
	draw::rect margin { area.x, area.y, gutter - px ( 4.0f ), area.h };
	int32_t page = base::most ( static_cast < int32_t > ( inner.h / row ) - 1, 1 );
	bool focused = stage_now.focus == id;
	bool changed = false;
	const pointer& mouse = stage_now.mouse;
	bool in_margin = text.breakable && stage_over ( margin );

	code_get ( text );

	if ( text.breakable && stage_pressed ( stage_id ( "breaks", id ), margin ) ) {
		int32_t line = static_cast < int32_t > ( base::floor ( ( mouse.y - inner.y + text.scroll ) / row ) );

		if ( line >= 0 && line < lines )
			code_break_toggle ( text, line + 1 );
	}

	if ( !in_margin && stage_drag ( id, area ) ) {
		int32_t line = base::clamp ( static_cast < int32_t > ( base::floor ( ( mouse.y - inner.y + text.scroll ) / row ) ), 0, lines - 1 );
		int32_t column = static_cast < int32_t > ( base::round ( ( mouse.x - inner.x + text.across ) / cell ) );
		int32_t at = code_at_column ( text, code_line_place ( text, line ), base::most ( column, 0 ) );

		if ( mouse.pressed ) {
			stage_now.focus = id;
			focused = true;

			if ( !mouse.shift )
				text.anchor = at;
		}

		text.caret = at;
		text.goal = -1;
		text.follow = true;
	}

	if ( stage_over ( area ) && mouse.wheel != 0.0f && !mouse.wheel_ctrl ) {
		if ( mouse.wheel_shift )
			text.across -= mouse.wheel * cell * 6.0f;
		else
			text.scroll -= mouse.wheel * row * 3.0f;
	}

	if ( stage_over ( area ) && mouse.wheel_across != 0.0f )
		text.across += mouse.wheel_across * cell * 6.0f;

	if ( focused )
		changed = code_type ( text, page );

	const char* all = code_get ( text );
	int32_t size = code_size ( text );

	lines = code_line_count ( text );

	int32_t caret_line = code_line_of ( text, text.caret );
	float caret_x = static_cast < float > ( code_column ( text, text.caret ) ) * cell;

	if ( text.follow ) {
		float top = static_cast < float > ( caret_line ) * row;

		if ( top < text.scroll )
			text.scroll = top;

		if ( top + row > text.scroll + inner.h )
			text.scroll = top + row - inner.h;

		if ( caret_x < text.across )
			text.across = caret_x;

		if ( caret_x + cell > text.across + inner.w )
			text.across = caret_x + cell - inner.w;

		text.follow = false;
	}

	int32_t longest = 0;

	for ( int32_t at = 0; at <= size; at = code_line_end ( text, at ) + 1 ) {
		int32_t column = code_column ( text, code_line_end ( text, at ) );

		longest = base::most ( longest, column );

		if ( at >= size )
			break;
	}

	text.scroll = base::clamp ( text.scroll, 0.0f, base::most ( static_cast < float > ( lines ) * row - inner.h, 0.0f ) );
	text.across = base::clamp ( text.across, 0.0f, base::most ( static_cast < float > ( longest + 2 ) * cell - inner.w, 0.0f ) );
	text.scroll = base::round ( text.scroll );
	text.across = base::round ( text.across );

	draw::fill_round ( target, area, px ( radius_control ), ink ( tone::SUNKEN ) );
	target.clip = draw::overlap ( kept, area );

	int32_t first = static_cast < int32_t > ( text.scroll / row );
	int32_t low = 0;
	int32_t high = 0;
	bool open_note = false;
	base::list < code_paint > paints;
	int32_t at = 0;

	code_range ( text, low, high );

	for ( int32_t line = 0; line < lines; line++ ) {
		int32_t start = at;
		int32_t end = code_line_end ( text, start );
		float y = inner.y + static_cast < float > ( line ) * row - text.scroll;

		code_paint_line ( all + start, end - start, text.language, open_note, paints );
		at = end + 1;

		if ( y + row < area.y || line < first - 1 )
			continue;

		if ( y > area.y + area.h )
			break;

		draw::rect strip { area.x, y, area.w, row };

		if ( text.paused == line + 1 )
			draw::fill ( target, strip, ink ( tone::WARN, 0.2f ) );
		else if ( text.marked == line + 1 )
			draw::fill ( target, strip, ink ( tone::RECORD, 0.16f ) );
		else if ( focused && line == caret_line && low == high )
			draw::fill ( target, strip, ink ( tone::HOVER, 0.6f ) );

		base::writer number;

		number.number ( line + 1 );
		target.clip = draw::overlap ( kept, area );

		if ( text.breakable && code_breaks_at ( text, line + 1 ) )
			draw::fill_round ( target, draw::rect { area.x + px ( 5.0f ), y + row * 0.5f - px ( 4.0f ), px ( 8.0f ), px ( 8.0f ) }, px ( 4.0f ), ink ( tone::RECORD ) );

		if ( text.paused == line + 1 )
			draw::triangle ( target, area.x + px ( 4.0f ), y + row * 0.5f - px ( 5.0f ), area.x + px ( 4.0f ), y + row * 0.5f + px ( 5.0f ), area.x + px ( 12.0f ), y + row * 0.5f, ink ( tone::WARN ) );

		draw::type_draw ( target, number.get ( ), draw::type_role::CODE, area.x + gutter - px ( 12.0f ) - draw::type_measure ( number.get ( ), draw::type_role::CODE, scale_now ), y + row * 0.5f, ink ( text.marked == line + 1 ? tone::RECORD : line == caret_line && focused ? tone::INK_SOFT : tone::INK_FAINT ), scale_now );
		target.clip = draw::overlap ( kept, draw::rect { inner.x - px ( 2.0f ), area.y, inner.w + px ( 6.0f ), area.h } );

		if ( high > low && high >= start && low <= end ) {
			int32_t from = base::most ( low, start );
			int32_t to = base::least ( high, end );
			float left = inner.x - text.across + static_cast < float > ( code_column ( text, from ) ) * cell;
			float right = inner.x - text.across + static_cast < float > ( code_column ( text, to ) ) * cell + ( high > end ? cell * 0.5f : 0.0f );

			draw::fill ( target, draw::rect { left, y, base::most ( right - left, 1.0f ), row }, ink ( tone::ACCENT, focused ? 0.28f : 0.14f ) );
		}

		int32_t column = 0;
		int32_t run = start;

		while ( run < end ) {
			char one = all [ run ];

			if ( one == '\t' ) {
				column = ( column / code_tab_width + 1 ) * code_tab_width;
				run++;
				continue;
			}

			if ( one == ' ' ) {
				column++;
				run++;
				continue;
			}

			code_paint kind = paints [ run - start ];
			int32_t stop = run;
			int32_t width = 0;

			while ( stop < end && all [ stop ] != '\t' && all [ stop ] != ' ' && paints [ stop - start ] == kind ) {
				if ( ( static_cast < uint8_t > ( all [ stop ] ) & 0xC0 ) != 0x80 )
					width++;

				stop++;
			}

			float x = inner.x - text.across + static_cast < float > ( column ) * cell;

			if ( x < inner.x + inner.w && x + static_cast < float > ( width ) * cell > inner.x - cell ) {
				base::text piece ( all + run, stop - run );

				draw::type_draw ( target, piece.get ( ), draw::type_role::CODE, x, y + row * 0.5f, code_ink ( kind ), scale_now );
			}

			column += width;
			run = stop;
		}

		if ( focused && line == caret_line ) {
			float x = base::round ( inner.x - text.across + caret_x );

			if ( x >= inner.x - 1.0f && x <= inner.x + inner.w + 1.0f )
				draw::fill ( target, draw::rect { x, y + px ( 2.0f ), 1.0f, row - px ( 4.0f ) }, ink ( tone::INK ) );
		}
	}

	target.clip = kept;
	draw::fill ( target, draw::rect { area.x + gutter - px ( 4.0f ), area.y + px ( 4.0f ), 1.0f, area.h - px ( 8.0f ) }, ink ( tone::LINE ) );
	draw::outline_round ( target, area, px ( radius_control ), 1.0f, ink ( focused ? tone::ACCENT : tone::LINE ) );

	return changed;
}