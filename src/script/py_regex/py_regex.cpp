#include "script/py_regex/py_regex.h"
#include "script/py_text/py_text.h"
#include "script/py_builtins/py_builtins.h"
#include "base/strings/strings.h"
#include "base/unicode/unicode.h"

int64_t script::py_re_place ( const py_re_source& s, int32_t byte ) {
	if ( s.bytes )
		return byte;

	int64_t count = 0;

	for ( int32_t i = 0; i < byte && i < s.size; i++ )
		if ( ( static_cast < uint8_t > ( s.text [ i ] ) & 0xC0 ) != 0x80 )
			count++;

	return count;
}

bool script::py_re_fail ( py_re_source& s, int32_t byte, const char* message ) {
	if ( s.problem != py_re_problem::NONE )
		return false;

	s.problem = py_re_problem::PATTERN;
	s.place = byte < 0 ? -1 : py_re_place ( s, byte );
	s.message.add ( message );
	s.tree.failed = true;

	return false;
}

bool script::py_re_fail_with ( py_re_source& s, int64_t place, base::writer& message ) {
	if ( s.problem != py_re_problem::NONE )
		return false;

	s.problem = py_re_problem::PATTERN;
	s.place = place;
	s.message.add ( message.get ( ), message.size ( ) );
	s.tree.failed = true;

	return false;
}

bool script::py_re_problem_at ( py_re_source& s, py_re_problem kind, const char* message ) {
	if ( s.problem != py_re_problem::NONE )
		return false;

	s.problem = kind;
	s.place = -1;
	s.message.add ( message );
	s.tree.failed = true;

	return false;
}

uint32_t script::py_re_code ( const py_re_source& s, int32_t at, int32_t& size ) {
	size = 0;

	if ( at >= s.size )
		return 0;

	uint32_t code = static_cast < uint8_t > ( s.text [ at ] );

	if ( s.bytes || code < 0x80 ) {
		size = 1;

		return code;
	}

	size = base::next_code ( s.text + at, code );

	if ( size <= 0 || at + size > s.size ) {
		size = 1;
		code = static_cast < uint8_t > ( s.text [ at ] );
	}

	return code;
}

int32_t script::py_re_token ( const py_re_source& s, int32_t at ) {
	int32_t size = 0;

	if ( at >= s.size )
		return 0;

	if ( s.text [ at ] != '\\' ) {
		py_re_code ( s, at, size );

		return size;
	}

	if ( at + 1 >= s.size )
		return -1;

	py_re_code ( s, at + 1, size );

	return 1 + size;
}

bool script::py_re_bad_end ( py_re_source& s ) {
	return py_re_fail ( s, s.size - 1, "bad escape (end of pattern)" );
}

bool script::py_re_take ( py_re_source& s, char letter ) {
	if ( s.at >= s.size || s.text [ s.at ] != letter )
		return false;

	s.at++;

	return true;
}

bool script::py_re_next_is ( const py_re_source& s, char letter ) {
	return s.at < s.size && s.text [ s.at ] == letter;
}

bool script::py_re_digit ( const py_re_source& s, int32_t at, int32_t base_of ) {
	if ( at >= s.size )
		return false;

	char one = s.text [ at ];

	if ( base_of == 8 )
		return one >= '0' && one <= '7';

	if ( base_of == 10 )
		return one >= '0' && one <= '9';

	return ( one >= '0' && one <= '9' ) || ( one >= 'a' && one <= 'f' ) || ( one >= 'A' && one <= 'F' );
}

int32_t script::py_re_flag_value ( uint32_t letter ) {
	switch ( letter ) {
		case 'i':
			return py_re_ignorecase;
		case 'L':
			return py_re_locale;
		case 'm':
			return py_re_multiline;
		case 's':
			return py_re_dotall;
		case 'x':
			return py_re_verbose;
		case 'a':
			return py_re_ascii;
		case 'u':
			return py_re_unicode;
		default:
			return 0;
	}
}

int32_t script::py_re_mode ( const py_re_source& s, int32_t add, int32_t del ) {
	int32_t flags = ( s.flags | add ) & ~del;
	int32_t mode = 0;

	if ( flags & py_re_ignorecase )
		mode |= base::regex_mode_fold;

	if ( flags & py_re_multiline )
		mode |= base::regex_mode_lines;

	if ( flags & py_re_dotall )
		mode |= base::regex_mode_dot_all;

	if ( s.bytes || ( flags & ( py_re_ascii | py_re_locale ) ) )
		mode |= base::regex_mode_ascii;

	return mode;
}

bool script::py_re_letter ( uint32_t code ) {
	if ( code < 0x80 )
		return ( code >= 'a' && code <= 'z' ) || ( code >= 'A' && code <= 'Z' );

	return py_category ( code, "L" );
}

void script::py_re_word_ranges ( base::regex_class& into ) {
	base::unicode_ranges ( "L", into.ranges );
	base::unicode_ranges ( "N", into.ranges );
	base::regex_class_add ( into, '_', '_' );
}

void script::py_re_category ( char letter, bool ascii, base::regex_class& into ) {
	base::regex_class plain;
	char lower = letter >= 'A' && letter <= 'Z' ? static_cast < char > ( letter + 32 ) : letter;

	if ( lower == 'd' ) {
		if ( ascii )
			base::regex_class_add ( plain, '0', '9' );
		else
			base::unicode_ranges ( "Nd", plain.ranges );
	} else if ( lower == 'w' ) {
		if ( ascii ) {
			base::regex_class_add ( plain, '0', '9' );
			base::regex_class_add ( plain, 'A', 'Z' );
			base::regex_class_add ( plain, '_', '_' );
			base::regex_class_add ( plain, 'a', 'z' );
		} else {
			py_re_word_ranges ( plain );
		}
	} else {
		base::regex_class_add ( plain, 0x09, 0x0D );
		base::regex_class_add ( plain, 0x20, 0x20 );

		if ( !ascii ) {
			const uint32_t spaces [ ] = { 0x1C, 0x1F, 0x85, 0x85, 0xA0, 0xA0, 0x1680, 0x1680, 0x2000, 0x200A, 0x2028, 0x2029, 0x202F, 0x202F, 0x205F, 0x205F, 0x3000, 0x3000 };

			for ( int32_t i = 0; i + 1 < static_cast < int32_t > ( sizeof ( spaces ) / sizeof ( spaces [ 0 ] ) ); i += 2 )
				base::regex_class_add ( plain, spaces [ i ], spaces [ i + 1 ] );
		}
	}

	base::regex_class_tidy ( plain );

	if ( lower == letter ) {
		for ( int32_t i = 0; i < plain.ranges.count ( ); i++ )
			into.ranges.push ( plain.ranges [ i ] );

		return;
	}

	uint32_t next = 0;

	for ( int32_t i = 0; i + 1 < plain.ranges.count ( ); i += 2 ) {
		if ( plain.ranges [ i ] > next )
			base::regex_class_add ( into, next, plain.ranges [ i ] - 1 );

		next = plain.ranges [ i + 1 ] + 1;
	}

	if ( next <= 0x10FFFF )
		base::regex_class_add ( into, next, 0x10FFFF );
}

int32_t script::py_re_char ( py_re_source& s, uint32_t code, int32_t mode ) {
	int32_t made = base::regex_node_add ( s.tree, base::regex_node_kind::CHAR );

	s.tree.nodes [ made ].code = code;
	s.tree.nodes [ made ].mode = mode;

	return made;
}

int32_t script::py_re_category_node ( py_re_source& s, char letter, int32_t mode ) {
	int32_t index = s.tree.classes.count ( );

	py_re_category ( letter, ( mode & base::regex_mode_ascii ) != 0, s.tree.classes.emplace ( ) );
	base::regex_class_tidy ( s.tree.classes [ index ] );

	int32_t made = base::regex_node_add ( s.tree, base::regex_node_kind::CLASS );

	s.tree.nodes [ made ].index = index;
	s.tree.nodes [ made ].mode = mode;

	return made;
}

bool script::py_re_until ( py_re_source& s, char terminator, const char* what, int32_t& from, int32_t& to ) {
	int32_t start = s.at;

	for ( ;; ) {
		int32_t size = py_re_token ( s, s.at );

		if ( size < 0 )
			return py_re_bad_end ( s );

		if ( size == 0 ) {
			base::writer message;

			if ( s.at == start ) {
				message.add ( "missing " ).add ( what );

				return py_re_fail_with ( s, py_re_place ( s, s.at ), message );
			}

			message.add ( "missing " ).letter ( terminator ).add ( ", unterminated name" );

			return py_re_fail_with ( s, py_re_place ( s, start ), message );
		}

		if ( size == 1 && s.text [ s.at ] == terminator ) {
			if ( s.at == start ) {
				base::writer message;

				message.add ( "missing " ).add ( what );

				return py_re_fail_with ( s, py_re_place ( s, s.at ), message );
			}

			from = start;
			to = s.at;
			s.at++;

			return true;
		}

		s.at += size;
	}
}

void script::py_re_quote_name ( const py_re_source& s, int32_t from, int32_t to, base::writer& out ) {
	if ( !s.bytes ) {
		py_text_repr ( s.text + from, to - from, out );

		return;
	}

	bool single = false;
	bool twin = false;

	for ( int32_t i = from; i < to; i++ ) {
		single = single || s.text [ i ] == '\'';
		twin = twin || s.text [ i ] == '"';
	}

	char quote = single && !twin ? '"' : '\'';
	const char* digits = "0123456789abcdef";

	out.letter ( quote );

	for ( int32_t i = from; i < to; i++ ) {
		uint8_t one = static_cast < uint8_t > ( s.text [ i ] );

		if ( one == '\\' || one == static_cast < uint8_t > ( quote ) ) {
			out.letter ( '\\' ).letter ( static_cast < char > ( one ) );
		} else if ( one == '\t' ) {
			out.add ( "\\t" );
		} else if ( one == '\n' ) {
			out.add ( "\\n" );
		} else if ( one == '\r' ) {
			out.add ( "\\r" );
		} else if ( one < 0x20 || one >= 0x7F ) {
			out.add ( "\\x" ).letter ( digits [ one >> 4 ] ).letter ( digits [ one & 15 ] );
		} else {
			out.letter ( static_cast < char > ( one ) );
		}
	}

	out.letter ( quote );
}

bool script::py_re_check_name ( py_re_source& s, int32_t from, int32_t to ) {
	bool plain = true;

	for ( int32_t i = from; i < to; i++ )
		plain = plain && static_cast < uint8_t > ( s.text [ i ] ) < 0x80;

	if ( ( s.bytes && !plain ) || !py_text_is ( py::STR_ISIDENTIFIER, s.text + from, to - from ) ) {
		base::writer message;

		message.add ( "bad character in group name " );
		py_re_quote_name ( s, from, to, message );

		return py_re_fail_with ( s, py_re_place ( s, from ), message );
	}

	return true;
}

int32_t script::py_re_find_name ( const py_re_source& s, const char* name, int32_t size ) {
	for ( int32_t i = 1; i < s.tree.names.count ( ); i++ )
		if ( s.tree.names [ i ].size == size && size > 0 && base::same ( s.tree.names [ i ].get ( ), name, size ) )
			return i;

	return -1;
}

bool script::py_re_closed ( const py_re_source& s, int32_t group ) {
	return group >= 1 && group <= s.tree.groups && s.low [ group ] >= 0;
}

bool script::py_re_behind_check ( py_re_source& s, int32_t group ) {
	if ( s.behind_groups < 0 )
		return true;

	if ( !py_re_closed ( s, group ) )
		return py_re_fail ( s, s.at, "cannot refer to an open group" );

	if ( group >= s.behind_groups )
		return py_re_fail ( s, s.at, "cannot refer to group defined in the same lookbehind subpattern" );

	return true;
}

bool script::py_re_hex ( py_re_source& s, int32_t start, int32_t digits, uint32_t& out ) {
	uint32_t made = 0;
	int32_t read = 0;

	while ( read < digits && py_re_digit ( s, s.at, 16 ) ) {
		char one = s.text [ s.at ];
		uint32_t digit = one >= '0' && one <= '9' ? one - '0' : one >= 'a' && one <= 'f' ? one - 'a' + 10 : one - 'A' + 10;

		made = made * 16 + digit;
		s.at++;
		read++;
	}

	if ( read < digits ) {
		base::writer message;

		message.add ( "incomplete escape " ).add ( s.text + start, s.at - start );

		return py_re_fail_with ( s, py_re_place ( s, start ), message );
	}

	out = made;

	return true;
}

bool script::py_re_named_code ( py_re_source& s, int32_t start, uint32_t& out ) {
	if ( !py_re_take ( s, '{' ) )
		return py_re_fail ( s, s.at, "missing {" );

	int32_t from = 0;
	int32_t to = 0;

	if ( !py_re_until ( s, '}', "character name", from, to ) )
		return false;

	out = 0;

	base::writer message;

	message.add ( "undefined character name " );
	py_re_quote_name ( s, from, to, message );

	return py_re_fail_with ( s, py_re_place ( s, start ), message );
}

int32_t script::py_re_escape ( py_re_source& s, int32_t add, int32_t del ) {
	int32_t start = s.at;

	if ( start + 1 >= s.size )
		return py_re_bad_end ( s ) ? -1 : -1;

	int32_t size = 0;
	uint32_t letter = py_re_code ( s, start + 1, size );
	int32_t mode = py_re_mode ( s, add, del );
	base::regex_node_kind edge = base::regex_node_kind::EMPTY;
	uint32_t code = 0;

	s.at = start + 1 + size;

	switch ( letter ) {
		case 'A':
			edge = base::regex_node_kind::BEGIN_TEXT;
			break;
		case 'Z':
		case 'z':
			edge = base::regex_node_kind::END_TEXT;
			break;
		case 'b':
			edge = base::regex_node_kind::WORD_EDGE;
			break;
		case 'B':
			edge = base::regex_node_kind::NOT_WORD_EDGE;
			break;
		case 'd':
		case 'D':
		case 's':
		case 'S':
		case 'w':
		case 'W':
			return py_re_category_node ( s, static_cast < char > ( letter ), mode );
		case 'a':
			return py_re_char ( s, 7, mode );
		case 'f':
			return py_re_char ( s, 12, mode );
		case 'n':
			return py_re_char ( s, 10, mode );
		case 'r':
			return py_re_char ( s, 13, mode );
		case 't':
			return py_re_char ( s, 9, mode );
		case 'v':
			return py_re_char ( s, 11, mode );
		case 'x':
			return py_re_hex ( s, start, 2, code ) ? py_re_char ( s, code, mode ) : -1;
		case '0': {
			int32_t value = 0;

			for ( int32_t i = 0; i < 2 && py_re_digit ( s, s.at, 8 ); i++ )
				value = value * 8 + ( s.text [ s.at++ ] - '0' );

			return py_re_char ( s, static_cast < uint32_t > ( value ), mode );
		}
		default:
			break;
	}

	if ( edge != base::regex_node_kind::EMPTY ) {
		int32_t made = base::regex_node_add ( s.tree, edge );

		s.tree.nodes [ made ].mode = mode;

		return made;
	}

	if ( !s.bytes && ( letter == 'u' || letter == 'U' ) ) {
		if ( !py_re_hex ( s, start, letter == 'u' ? 4 : 8, code ) )
			return -1;

		if ( code > 0x10FFFF ) {
			base::writer message;

			message.add ( "bad escape " ).add ( s.text + start, s.at - start );

			return py_re_fail_with ( s, py_re_place ( s, start ), message ) ? -1 : -1;
		}

		return py_re_char ( s, code, mode );
	}

	if ( !s.bytes && letter == 'N' )
		return py_re_named_code ( s, start, code ) ? py_re_char ( s, code, mode ) : -1;

	if ( letter >= '1' && letter <= '9' ) {
		int64_t group = letter - '0';

		if ( py_re_digit ( s, s.at, 10 ) ) {
			char second = s.text [ s.at++ ];

			if ( letter <= '7' && second <= '7' && py_re_digit ( s, s.at, 8 ) ) {
				char third = s.text [ s.at++ ];
				int32_t value = ( static_cast < int32_t > ( letter ) - '0' ) * 64 + ( second - '0' ) * 8 + ( third - '0' );

				if ( value > 0377 ) {
					base::writer message;

					message.add ( "octal escape value " ).add ( s.text + start, s.at - start ).add ( " outside of range 0-0o377" );

					return py_re_fail_with ( s, py_re_place ( s, start ), message ) ? -1 : -1;
				}

				return py_re_char ( s, static_cast < uint32_t > ( value ), mode );
			}

			group = group * 10 + ( second - '0' );
		}

		if ( group <= s.tree.groups ) {
			if ( !py_re_closed ( s, static_cast < int32_t > ( group ) ) )
				return py_re_fail ( s, start, "cannot refer to an open group" ) ? -1 : -1;

			if ( !py_re_behind_check ( s, static_cast < int32_t > ( group ) ) )
				return -1;

			int32_t made = base::regex_node_add ( s.tree, base::regex_node_kind::BACKREF );

			s.tree.nodes [ made ].index = static_cast < int32_t > ( group );
			s.tree.nodes [ made ].mode = mode;

			return made;
		}

		base::writer message;

		message.add ( "invalid group reference " ).number ( group );

		return py_re_fail_with ( s, py_re_place ( s, start + 1 ), message ) ? -1 : -1;
	}

	if ( letter < 0x80 && py_re_letter ( letter ) ) {
		base::writer message;

		message.add ( "bad escape " ).add ( s.text + start, s.at - start );

		return py_re_fail_with ( s, py_re_place ( s, start ), message ) ? -1 : -1;
	}

	return py_re_char ( s, letter, mode );
}

bool script::py_re_set_escape ( py_re_source& s, uint32_t& code, char& category ) {
	int32_t start = s.at;

	category = 0;

	if ( start + 1 >= s.size )
		return py_re_bad_end ( s );

	int32_t size = 0;
	uint32_t letter = py_re_code ( s, start + 1, size );

	s.at = start + 1 + size;

	switch ( letter ) {
		case 'a':
			code = 7;
			return true;
		case 'b':
			code = 8;
			return true;
		case 'f':
			code = 12;
			return true;
		case 'n':
			code = 10;
			return true;
		case 'r':
			code = 13;
			return true;
		case 't':
			code = 9;
			return true;
		case 'v':
			code = 11;
			return true;
		case '\\':
			code = '\\';
			return true;
		case 'd':
		case 'D':
		case 's':
		case 'S':
		case 'w':
		case 'W':
			category = static_cast < char > ( letter );
			return true;
		case 'x':
			return py_re_hex ( s, start, 2, code );
		default:
			break;
	}

	if ( !s.bytes && ( letter == 'u' || letter == 'U' ) ) {
		if ( !py_re_hex ( s, start, letter == 'u' ? 4 : 8, code ) )
			return false;

		if ( code <= 0x10FFFF )
			return true;

		base::writer message;

		message.add ( "bad escape " ).add ( s.text + start, s.at - start );

		return py_re_fail_with ( s, py_re_place ( s, start ), message );
	}

	if ( !s.bytes && letter == 'N' )
		return py_re_named_code ( s, start, code );

	if ( letter >= '0' && letter <= '7' ) {
		int32_t value = static_cast < int32_t > ( letter ) - '0';

		for ( int32_t i = 0; i < 2 && py_re_digit ( s, s.at, 8 ); i++ )
			value = value * 8 + ( s.text [ s.at++ ] - '0' );

		if ( value > 0377 ) {
			base::writer message;

			message.add ( "octal escape value " ).add ( s.text + start, s.at - start ).add ( " outside of range 0-0o377" );

			return py_re_fail_with ( s, py_re_place ( s, start ), message );
		}

		code = static_cast < uint32_t > ( value );

		return true;
	}

	if ( ( letter >= '8' && letter <= '9' ) || ( letter < 0x80 && py_re_letter ( letter ) ) ) {
		base::writer message;

		message.add ( "bad escape " ).add ( s.text + start, s.at - start );

		return py_re_fail_with ( s, py_re_place ( s, start ), message );
	}

	code = letter;

	return true;
}

int32_t script::py_re_set ( py_re_source& s, int32_t add, int32_t del ) {
	int32_t here = s.at;
	int32_t mode = py_re_mode ( s, add, del );
	bool ascii = ( mode & base::regex_mode_ascii ) != 0;
	int32_t index = s.tree.classes.count ( );
	int32_t count = 0;

	s.tree.classes.emplace ( );
	s.at++;

	bool negate = py_re_take ( s, '^' );

	for ( ;; ) {
		if ( s.at >= s.size )
			return py_re_fail ( s, here, "unterminated character set" ) ? -1 : -1;

		if ( s.text [ s.at ] == ']' && count > 0 ) {
			s.at++;
			break;
		}

		int32_t this_at = s.at;
		uint32_t low = 0;
		char category = 0;
		int32_t size = 0;

		if ( s.text [ s.at ] == '\\' ) {
			if ( !py_re_set_escape ( s, low, category ) )
				return -1;
		} else {
			low = py_re_code ( s, s.at, size );
			s.at += size;
		}

		int32_t this_token = py_re_token ( s, this_at );

		count++;

		if ( !py_re_take ( s, '-' ) ) {
			if ( category )
				py_re_category ( category, ascii, s.tree.classes [ index ] );
			else
				base::regex_class_add ( s.tree.classes [ index ], low, low );

			continue;
		}

		if ( s.at >= s.size )
			return py_re_fail ( s, here, "unterminated character set" ) ? -1 : -1;

		if ( s.text [ s.at ] == ']' ) {
			s.at++;

			if ( category )
				py_re_category ( category, ascii, s.tree.classes [ index ] );
			else
				base::regex_class_add ( s.tree.classes [ index ], low, low );

			base::regex_class_add ( s.tree.classes [ index ], '-', '-' );
			break;
		}

		int32_t that_at = s.at;
		uint32_t high = 0;
		char other = 0;

		if ( s.text [ s.at ] == '\\' ) {
			if ( !py_re_set_escape ( s, high, other ) )
				return -1;
		} else {
			high = py_re_code ( s, s.at, size );
			s.at += size;
		}

		if ( category || other || high < low ) {
			int32_t that_token = py_re_token ( s, that_at );
			base::writer message;
			int32_t back = ( s.text [ this_at ] == '\\' ? 2 : 1 ) + 1 + ( s.text [ that_at ] == '\\' ? 2 : 1 );

			message.add ( "bad character range " ).add ( s.text + this_at, this_token ).letter ( '-' ).add ( s.text + that_at, that_token );

			return py_re_fail_with ( s, py_re_place ( s, s.at ) - back, message ) ? -1 : -1;
		}

		base::regex_class_add ( s.tree.classes [ index ], low, high );
	}

	base::regex_class_tidy ( s.tree.classes [ index ] );
	s.tree.classes [ index ].negated = negate;

	int32_t made = base::regex_node_add ( s.tree, base::regex_node_kind::CLASS );

	s.tree.nodes [ made ].index = index;
	s.tree.nodes [ made ].mode = mode;

	return made;
}

bool script::py_re_repeat ( py_re_source& s, int32_t concat, int32_t mode ) {
	int32_t here = s.at;
	char kind = s.text [ s.at++ ];
	int64_t least = kind == '+' ? 1 : 0;
	int64_t most = kind == '?' ? 1 : -1;

	if ( kind == '{' ) {
		if ( py_re_next_is ( s, '}' ) ) {
			s.tree.nodes [ concat ].kids.push ( py_re_char ( s, '{', mode ) );

			return true;
		}

		int64_t low = 0;
		int64_t high = 0;
		bool low_digits = false;
		bool high_digits = false;

		while ( py_re_digit ( s, s.at, 10 ) ) {
			low = low < 1000000000000000ll ? low * 10 + ( s.text [ s.at ] - '0' ) : low;
			low_digits = true;
			s.at++;
		}

		bool comma = py_re_take ( s, ',' );

		if ( comma ) {
			while ( py_re_digit ( s, s.at, 10 ) ) {
				high = high < 1000000000000000ll ? high * 10 + ( s.text [ s.at ] - '0' ) : high;
				high_digits = true;
				s.at++;
			}
		} else {
			high = low;
			high_digits = low_digits;
		}

		if ( !py_re_take ( s, '}' ) ) {
			s.tree.nodes [ concat ].kids.push ( py_re_char ( s, '{', mode ) );
			s.at = here + 1;

			return true;
		}

		if ( low_digits ) {
			least = low;

			if ( least >= py_re_most_repeat )
				return py_re_problem_at ( s, py_re_problem::OVERFLOW, "the repetition number is too large" );
		}

		if ( high_digits ) {
			most = high;

			if ( most >= py_re_most_repeat )
				return py_re_problem_at ( s, py_re_problem::OVERFLOW, "the repetition number is too large" );

			if ( most < least )
				return py_re_fail ( s, here + 1, "min repeat greater than max repeat" );
		}
	}

	base::list < int32_t >& kids = s.tree.nodes [ concat ].kids;

	if ( kids.empty ( ) )
		return py_re_fail ( s, here, "nothing to repeat" );

	int32_t item = kids [ kids.count ( ) - 1 ];
	base::regex_node_kind was = s.tree.nodes [ item ].kind;

	if ( was == base::regex_node_kind::BEGIN || was == base::regex_node_kind::END || was == base::regex_node_kind::BEGIN_TEXT || was == base::regex_node_kind::END_TEXT || was == base::regex_node_kind::WORD_EDGE || was == base::regex_node_kind::NOT_WORD_EDGE )
		return py_re_fail ( s, here, "nothing to repeat" );

	if ( was == base::regex_node_kind::REPEAT )
		return py_re_fail ( s, here, "multiple repeat" );

	bool lazy = py_re_take ( s, '?' );
	bool possessive = !lazy && py_re_take ( s, '+' );
	int32_t made = base::regex_node_add ( s.tree, base::regex_node_kind::REPEAT );
	base::regex_node& node = s.tree.nodes [ made ];

	node.least = static_cast < int32_t > ( least > py_re_count_cap ? py_re_count_cap : least );
	node.most = most < 0 ? -1 : static_cast < int32_t > ( most > py_re_count_cap ? py_re_count_cap : most );
	node.greedy = !lazy;
	node.possessive = possessive;
	node.kids.push ( item );

	base::list < int32_t >& again = s.tree.nodes [ concat ].kids;

	again [ again.count ( ) - 1 ] = made;

	return true;
}

bool script::py_re_flags ( py_re_source& s, int32_t letter_at, int32_t& add, int32_t& del, bool& global ) {
	int32_t size = 0;
	uint32_t letter = py_re_code ( s, letter_at, size );

	add = 0;
	del = 0;
	global = false;

	if ( letter != '-' ) {
		for ( ;; ) {
			int32_t flag = py_re_flag_value ( letter );

			if ( !s.bytes && letter == 'L' )
				return py_re_fail ( s, s.at, "bad inline flags: cannot use 'L' flag with a str pattern" );

			if ( s.bytes && letter == 'u' )
				return py_re_fail ( s, s.at, "bad inline flags: cannot use 'u' flag with a bytes pattern" );

			add |= flag;

			if ( ( flag & py_re_type_flags ) && ( add & py_re_type_flags ) != flag )
				return py_re_fail ( s, s.at, "bad inline flags: flags 'a', 'u' and 'L' are incompatible" );

			int32_t token = py_re_token ( s, s.at );

			if ( token < 0 )
				return py_re_bad_end ( s );

			if ( token == 0 )
				return py_re_fail ( s, s.at, "missing -, : or )" );

			int32_t token_at = s.at;

			letter = token == 1 ? py_re_code ( s, s.at, size ) : '\\';
			s.at += token;

			if ( letter == ')' || letter == '-' || letter == ':' )
				break;

			if ( !py_re_flag_value ( letter ) )
				return py_re_fail ( s, token_at, token == 1 && py_re_letter ( letter ) ? "unknown flag" : "missing -, : or )" );
		}
	}

	if ( letter == ')' ) {
		s.flags |= add;
		global = true;

		return true;
	}

	if ( letter == '-' ) {
		for ( bool first = true; ; first = false ) {
			int32_t token = py_re_token ( s, s.at );

			if ( token < 0 )
				return py_re_bad_end ( s );

			if ( token == 0 )
				return py_re_fail ( s, s.at, first ? "missing flag" : "missing :" );

			int32_t token_at = s.at;

			letter = token == 1 ? py_re_code ( s, s.at, size ) : '\\';
			s.at += token;

			if ( !first && letter == ':' )
				break;

			int32_t flag = py_re_flag_value ( letter );

			if ( !flag )
				return py_re_fail ( s, token_at, token == 1 && py_re_letter ( letter ) ? "unknown flag" : first ? "missing flag" : "missing :" );

			if ( flag & py_re_type_flags )
				return py_re_fail ( s, s.at, "bad inline flags: cannot turn off flags 'a', 'u' and 'L'" );

			del |= flag;
		}
	}

	if ( add & del )
		return py_re_fail ( s, s.at - 1, "bad inline flags: flag turned on and off" );

	return true;
}

int32_t script::py_re_group ( py_re_source& s, int32_t add, int32_t del, bool& verbose, int32_t nested, bool first, int32_t concat ) {
	int32_t start = s.at;
	bool capture = true;
	bool atomic = false;
	int32_t name_from = -1;
	int32_t name_to = -1;
	int32_t add_more = 0;
	int32_t del_more = 0;
	int32_t size = 0;

	s.at++;

	if ( py_re_take ( s, '?' ) ) {
		int32_t letter_at = s.at;
		int32_t token = py_re_token ( s, s.at );

		if ( token < 0 )
			return py_re_bad_end ( s ) ? -1 : -1;

		if ( token == 0 )
			return py_re_fail ( s, s.at, "unexpected end of pattern" ) ? -1 : -1;

		uint32_t letter = token == 1 ? py_re_code ( s, s.at, size ) : '\\';

		s.at += token;

		if ( letter == 'P' ) {
			if ( py_re_take ( s, '<' ) ) {
				if ( !py_re_until ( s, '>', "group name", name_from, name_to ) || !py_re_check_name ( s, name_from, name_to ) )
					return -1;
			} else if ( py_re_take ( s, '=' ) ) {
				int32_t from = 0;
				int32_t to = 0;

				if ( !py_re_until ( s, ')', "group name", from, to ) || !py_re_check_name ( s, from, to ) )
					return -1;

				int32_t group = py_re_find_name ( s, s.text + from, to - from );

				if ( group < 0 ) {
					base::writer message;

					message.add ( "unknown group name " );
					py_re_quote_name ( s, from, to, message );

					return py_re_fail_with ( s, py_re_place ( s, from ), message ) ? -1 : -1;
				}

				if ( !py_re_closed ( s, group ) )
					return py_re_fail ( s, from, "cannot refer to an open group" ) ? -1 : -1;

				if ( !py_re_behind_check ( s, group ) )
					return -1;

				int32_t made = base::regex_node_add ( s.tree, base::regex_node_kind::BACKREF );

				s.tree.nodes [ made ].index = group;
				s.tree.nodes [ made ].mode = py_re_mode ( s, add, del );

				return made;
			} else {
				int32_t next = py_re_token ( s, s.at );

				if ( next < 0 )
					return py_re_bad_end ( s ) ? -1 : -1;

				if ( next == 0 )
					return py_re_fail ( s, s.at, "unexpected end of pattern" ) ? -1 : -1;

				base::writer message;

				message.add ( "unknown extension ?P" ).add ( s.text + s.at, next );
				s.at += next;

				return py_re_fail_with ( s, py_re_place ( s, letter_at - 1 ), message ) ? -1 : -1;
			}
		} else if ( letter == ':' ) {
			capture = false;
		} else if ( letter == '#' ) {
			for ( ;; ) {
				int32_t next = py_re_token ( s, s.at );

				if ( next < 0 )
					return py_re_bad_end ( s ) ? -1 : -1;

				if ( next == 0 )
					return py_re_fail ( s, start, "missing ), unterminated comment" ) ? -1 : -1;

				bool close = next == 1 && s.text [ s.at ] == ')';

				s.at += next;

				if ( close )
					return -2;
			}
		} else if ( letter == '=' || letter == '!' || letter == '<' ) {
			bool behind = letter == '<';
			uint32_t which = letter;

			if ( behind ) {
				int32_t next = py_re_token ( s, s.at );

				if ( next < 0 )
					return py_re_bad_end ( s ) ? -1 : -1;

				if ( next == 0 )
					return py_re_fail ( s, s.at, "unexpected end of pattern" ) ? -1 : -1;

				which = next == 1 ? static_cast < uint8_t > ( s.text [ s.at ] ) : '\\';

				if ( which != '=' && which != '!' ) {
					base::writer message;

					message.add ( "unknown extension ?<" ).add ( s.text + s.at, next );
					s.at += next;

					return py_re_fail_with ( s, py_re_place ( s, letter_at - 1 ), message ) ? -1 : -1;
				}

				s.at++;
			}

			int32_t saved = s.behind_groups;

			if ( behind && s.behind_groups < 0 )
				s.behind_groups = s.tree.groups + 1;

			int32_t body = py_re_branches ( s, add, del, verbose, nested + 1 );

			if ( body < 0 )
				return -1;

			if ( behind )
				s.behind_groups = saved;

			if ( !py_re_take ( s, ')' ) )
				return py_re_fail ( s, start, "missing ), unterminated subpattern" ) ? -1 : -1;

			int32_t made = base::regex_node_add ( s.tree, base::regex_node_kind::LOOK );

			s.tree.nodes [ made ].behind = behind;
			s.tree.nodes [ made ].negate = which == '!';
			s.tree.nodes [ made ].kids.push ( body );

			if ( behind )
				s.behinds.push ( made );

			return made;
		} else if ( letter == '(' ) {
			int32_t from = 0;
			int32_t to = 0;

			if ( !py_re_until ( s, ')', "group name", from, to ) )
				return -1;

			bool numeric = true;
			int64_t value = 0;

			for ( int32_t i = from; i < to; i++ ) {
				numeric = numeric && s.text [ i ] >= '0' && s.text [ i ] <= '9';
				value = numeric && value < 1000000000000ll ? value * 10 + ( s.text [ i ] - '0' ) : value;
			}

			int32_t group = 0;

			if ( !numeric ) {
				if ( !py_re_check_name ( s, from, to ) )
					return -1;

				group = py_re_find_name ( s, s.text + from, to - from );

				if ( group < 0 ) {
					base::writer message;

					message.add ( "unknown group name " );
					py_re_quote_name ( s, from, to, message );

					return py_re_fail_with ( s, py_re_place ( s, from ), message ) ? -1 : -1;
				}
			} else {
				if ( value == 0 )
					return py_re_fail ( s, from, "bad group number" ) ? -1 : -1;

				if ( value >= py_re_most_groups ) {
					base::writer message;

					message.add ( "invalid group reference " ).number ( value );

					return py_re_fail_with ( s, py_re_place ( s, from ), message ) ? -1 : -1;
				}

				group = static_cast < int32_t > ( value );

				bool known = false;

				for ( int32_t each : s.refs )
					known = known || each == group;

				if ( !known ) {
					s.refs.push ( group );
					s.ref_places.push ( static_cast < int32_t > ( py_re_place ( s, from ) ) );
				}
			}

			if ( !py_re_behind_check ( s, group ) )
				return -1;

			int32_t yes = py_re_items ( s, add, del, verbose, nested + 1, false );

			if ( yes < 0 )
				return -1;

			int32_t no = -1;

			if ( py_re_take ( s, '|' ) ) {
				no = py_re_items ( s, add, del, verbose, nested + 1, false );

				if ( no < 0 )
					return -1;

				if ( py_re_next_is ( s, '|' ) )
					return py_re_fail ( s, s.at, "conditional backref with more than two branches" ) ? -1 : -1;
			}

			if ( !py_re_take ( s, ')' ) )
				return py_re_fail ( s, start, "missing ), unterminated subpattern" ) ? -1 : -1;

			int32_t made = base::regex_node_add ( s.tree, base::regex_node_kind::CONDITION );

			s.tree.nodes [ made ].index = group;
			s.tree.nodes [ made ].kids.push ( yes );

			if ( no >= 0 )
				s.tree.nodes [ made ].kids.push ( no );

			return made;
		} else if ( letter == '>' ) {
			capture = false;
			atomic = true;
		} else if ( token == 1 && ( py_re_flag_value ( letter ) || letter == '-' ) ) {
			bool global = false;

			if ( !py_re_flags ( s, letter_at, add_more, del_more, global ) )
				return -1;

			if ( global ) {
				if ( !first || !s.tree.nodes [ concat ].kids.empty ( ) )
					return py_re_fail ( s, start, "global flags not at the start of the expression" ) ? -1 : -1;

				verbose = ( s.flags & py_re_verbose ) != 0;

				return -2;
			}

			capture = false;
		} else {
			base::writer message;

			message.add ( "unknown extension ?" ).add ( s.text + letter_at, token );

			return py_re_fail_with ( s, py_re_place ( s, letter_at - 1 ), message ) ? -1 : -1;
		}
	}

	int32_t group = -1;

	if ( capture ) {
		group = ++s.tree.groups;

		if ( name_from >= 0 ) {
			int32_t old = py_re_find_name ( s, s.text + name_from, name_to - name_from );

			if ( old >= 0 ) {
				base::writer message;

				message.add ( "redefinition of group name " );
				py_re_quote_name ( s, name_from, name_to, message );
				message.add ( " as group " ).number ( group ).add ( "; was group " ).number ( old );

				return py_re_fail_with ( s, py_re_place ( s, name_from ), message ) ? -1 : -1;
			}

			s.tree.names.push ( base::text ( s.text + name_from, name_to - name_from ) );
		} else {
			s.tree.names.push ( base::text ( ) );
		}

		s.low.push ( -1 );
		s.high.push ( -1 );
	}

	bool inner_verbose = ( verbose || ( add_more & py_re_verbose ) ) && !( del_more & py_re_verbose );
	int32_t inner_add = ( add | add_more ) & ~del_more;
	int32_t inner_del = ( del | del_more ) & ~add_more;
	int32_t body = py_re_branches ( s, inner_add, inner_del, inner_verbose, nested + 1 );

	if ( body < 0 )
		return -1;

	if ( !py_re_take ( s, ')' ) )
		return py_re_fail ( s, start, "missing ), unterminated subpattern" ) ? -1 : -1;

	if ( group >= 0 ) {
		int64_t low = 0;
		int64_t high = 0;

		py_re_width ( s, body, low, high );
		s.low [ group ] = low;
		s.high [ group ] = high;

		int32_t made = base::regex_node_add ( s.tree, base::regex_node_kind::GROUP );

		s.tree.nodes [ made ].index = group;
		s.tree.nodes [ made ].kids.push ( body );

		return made;
	}

	if ( atomic ) {
		int32_t made = base::regex_node_add ( s.tree, base::regex_node_kind::ATOMIC );

		s.tree.nodes [ made ].kids.push ( body );

		return made;
	}

	return body;
}

int32_t script::py_re_items ( py_re_source& s, int32_t add, int32_t del, bool verbose, int32_t nested, bool first ) {
	int32_t concat = base::regex_node_add ( s.tree, base::regex_node_kind::CONCAT );

	while ( s.problem == py_re_problem::NONE && s.at < s.size ) {
		char one = s.text [ s.at ];

		if ( one == '|' || one == ')' )
			break;

		if ( verbose && ( one == ' ' || one == '\t' || one == '\n' || one == '\r' || one == '\v' || one == '\f' ) ) {
			s.at++;
			continue;
		}

		if ( verbose && one == '#' ) {
			s.at++;

			for ( ;; ) {
				int32_t next = py_re_token ( s, s.at );

				if ( next < 0 )
					return py_re_bad_end ( s ) ? -1 : -1;

				if ( next == 0 )
					break;

				bool line = next == 1 && s.text [ s.at ] == '\n';

				s.at += next;

				if ( line )
					break;
			}

			continue;
		}

		int32_t mode = py_re_mode ( s, add, del );
		int32_t made = -2;

		if ( one == '\\' ) {
			made = py_re_escape ( s, add, del );
		} else if ( one == '[' ) {
			made = py_re_set ( s, add, del );
		} else if ( one == '*' || one == '+' || one == '?' || one == '{' ) {
			if ( !py_re_repeat ( s, concat, mode ) )
				return -1;
		} else if ( one == '.' || one == '^' || one == '$' ) {
			s.at++;
			made = base::regex_node_add ( s.tree, one == '.' ? base::regex_node_kind::ANY : one == '^' ? base::regex_node_kind::BEGIN : base::regex_node_kind::END );
			s.tree.nodes [ made ].mode = mode;
		} else if ( one == '(' ) {
			made = py_re_group ( s, add, del, verbose, nested, first, concat );
		} else {
			int32_t size = 0;
			uint32_t code = py_re_code ( s, s.at, size );

			s.at += size;
			made = py_re_char ( s, code, mode );
		}

		if ( made == -1 )
			return -1;

		if ( made >= 0 )
			s.tree.nodes [ concat ].kids.push ( made );
	}

	return s.problem == py_re_problem::NONE ? concat : -1;
}

int32_t script::py_re_branches ( py_re_source& s, int32_t add, int32_t del, bool verbose, int32_t nested ) {
	int32_t first = py_re_items ( s, add, del, verbose, nested + 1, nested == 0 );

	if ( first < 0 || !py_re_next_is ( s, '|' ) )
		return first;

	int32_t made = base::regex_node_add ( s.tree, base::regex_node_kind::ALTERNATE );

	s.tree.nodes [ made ].kids.push ( first );

	while ( py_re_take ( s, '|' ) ) {
		if ( nested == 0 )
			verbose = ( s.flags & py_re_verbose ) != 0 || verbose;

		int32_t next = py_re_items ( s, add, del, verbose, nested + 1, false );

		if ( next < 0 )
			return -1;

		s.tree.nodes [ made ].kids.push ( next );
	}

	return made;
}

void script::py_re_width ( const py_re_source& s, int32_t node, int64_t& low, int64_t& high ) {
	const base::regex_node& made = s.tree.nodes [ node ];

	low = 0;
	high = 0;

	switch ( made.kind ) {
		case base::regex_node_kind::CHAR:
		case base::regex_node_kind::ANY:
		case base::regex_node_kind::CLASS:
			low = 1;
			high = 1;
			return;
		case base::regex_node_kind::GROUP:
		case base::regex_node_kind::ATOMIC:
			py_re_width ( s, made.kids [ 0 ], low, high );
			return;
		case base::regex_node_kind::CONCAT:
			for ( int32_t kid : made.kids ) {
				int64_t one = 0;
				int64_t two = 0;

				py_re_width ( s, kid, one, two );
				low = low + one > py_re_widest ? py_re_widest : low + one;
				high = high + two > py_re_widest ? py_re_widest : high + two;
			}

			return;
		case base::regex_node_kind::ALTERNATE:
			low = py_re_widest;

			for ( int32_t kid : made.kids ) {
				int64_t one = 0;
				int64_t two = 0;

				py_re_width ( s, kid, one, two );
				low = one < low ? one : low;
				high = two > high ? two : high;
			}

			return;
		case base::regex_node_kind::REPEAT: {
			int64_t one = 0;
			int64_t two = 0;

			py_re_width ( s, made.kids [ 0 ], one, two );
			low = made.least > 0 && one > py_re_widest / made.least ? py_re_widest : one * made.least;

			if ( made.most < 0 )
				high = two > 0 ? py_re_widest : 0;
			else
				high = made.most > 0 && two > py_re_widest / made.most ? py_re_widest : two * made.most;

			return;
		}
		case base::regex_node_kind::BACKREF:
			if ( made.index >= 1 && made.index < s.low.count ( ) && s.low [ made.index ] >= 0 ) {
				low = s.low [ made.index ];
				high = s.high [ made.index ];
			}

			return;
		case base::regex_node_kind::CONDITION: {
			py_re_width ( s, made.kids [ 0 ], low, high );

			if ( made.kids.count ( ) < 2 ) {
				low = 0;

				return;
			}

			int64_t one = 0;
			int64_t two = 0;

			py_re_width ( s, made.kids [ 1 ], one, two );
			low = one < low ? one : low;
			high = two > high ? two : high;

			return;
		}
		default:
			return;
	}
}

bool script::py_re_compile ( const char* pattern, int32_t size, bool bytes, int32_t flags, py_re_source& s, base::regex& out, int32_t& final_flags ) {
	s.text = pattern ? pattern : "";
	s.size = size;
	s.bytes = bytes;
	s.flags = flags;
	s.tree.python = true;
	s.tree.names.push ( base::text ( ) );
	s.low.push ( 0 );
	s.high.push ( 0 );

	int32_t root = py_re_branches ( s, 0, 0, ( flags & py_re_verbose ) != 0, 0 );

	if ( root < 0 || s.problem != py_re_problem::NONE )
		return false;

	int32_t final = s.flags;

	if ( !bytes ) {
		if ( final & py_re_locale )
			return py_re_problem_at ( s, py_re_problem::VALUE, "cannot use LOCALE flag with a str pattern" );

		if ( !( final & py_re_ascii ) )
			final |= py_re_unicode;
		else if ( final & py_re_unicode )
			return py_re_problem_at ( s, py_re_problem::VALUE, "ASCII and UNICODE flags are incompatible" );
	} else {
		if ( final & py_re_unicode )
			return py_re_problem_at ( s, py_re_problem::VALUE, "cannot use UNICODE flag with a bytes pattern" );

		if ( ( final & py_re_locale ) && ( final & py_re_ascii ) )
			return py_re_problem_at ( s, py_re_problem::VALUE, "ASCII and LOCALE flags are incompatible" );
	}

	if ( s.at < s.size )
		return py_re_fail ( s, s.at, "unbalanced parenthesis" );

	for ( int32_t i = 0; i < s.refs.count ( ); i++ ) {
		if ( s.refs [ i ] > s.tree.groups ) {
			base::writer message;

			message.add ( "invalid group reference " ).number ( s.refs [ i ] );

			return py_re_fail_with ( s, s.ref_places [ i ], message );
		}
	}

	for ( int32_t node : s.behinds ) {
		int64_t low = 0;
		int64_t high = 0;

		py_re_width ( s, s.tree.nodes [ node ].kids [ 0 ], low, high );

		if ( low != high )
			return py_re_fail ( s, -1, "look-behind requires fixed-width pattern" );

		s.tree.nodes [ node ].least = static_cast < int32_t > ( low > py_re_count_cap ? py_re_count_cap : low );
	}

	base::writer problem;

	out = base::regex ( );
	out.python = true;
	out.raw = bytes;
	out.groups = s.tree.groups;
	out.names = s.tree.names;
	out.classes = s.tree.classes;

	if ( !bytes ) {
		out.word = out.classes.count ( );
		py_re_word_ranges ( out.classes.emplace ( ) );
		base::regex_class_tidy ( out.classes [ out.word ] );
	}

	out.code.emplace ( ).kind = base::regex_op_kind::SAVE;

	if ( !base::regex_emit ( out, s.tree, root, problem ) )
		return py_re_problem_at ( s, py_re_problem::OVERFLOW, "regular expression code size limit exceeded" );

	base::regex_op& close = out.code.emplace ( );

	close.kind = base::regex_op_kind::SAVE;
	close.a = 1;
	out.code.emplace ( ).kind = base::regex_op_kind::MATCH;
	out.last = 2 * ( out.groups + 1 ) + out.registers++;
	final_flags = final;

	return true;
}