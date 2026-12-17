#include "base/regex/regex.h"
#include "base/strings/strings.h"
#include "base/unicode/unicode.h"

uint32_t base::regex_fold ( uint32_t code ) {
	if ( code >= 'A' && code <= 'Z' )
		return code + 32;

	if ( code >= 0xC0 && code <= 0xDE && code != 0xD7 )
		return code + 32;

	if ( code >= 0x391 && code <= 0x3A9 && code != 0x3A2 )
		return code + 32;

	if ( code >= 0x410 && code <= 0x42F )
		return code + 32;

	if ( code >= 0x400 && code <= 0x40F )
		return code + 80;

	return code;
}

uint32_t base::regex_unfold ( uint32_t code ) {
	if ( code >= 'a' && code <= 'z' )
		return code - 32;

	if ( code >= 0xE0 && code <= 0xFE && code != 0xF7 )
		return code - 32;

	if ( code >= 0x3B1 && code <= 0x3C9 && code != 0x3C2 )
		return code - 32;

	if ( code >= 0x430 && code <= 0x44F )
		return code - 32;

	if ( code >= 0x450 && code <= 0x45F )
		return code - 80;

	return code;
}

bool base::regex_is_word ( uint32_t code ) {
	return ( code >= '0' && code <= '9' ) || ( code >= 'A' && code <= 'Z' ) || ( code >= 'a' && code <= 'z' ) || code == '_';
}

void base::regex_class_add ( regex_class& into, uint32_t low, uint32_t high ) {
	into.ranges.push ( low );
	into.ranges.push ( high );
}

void base::regex_class_named ( regex_class& into, char letter ) {
	regex_class plain;
	char lower = letter >= 'A' && letter <= 'Z' ? static_cast < char > ( letter + 32 ) : letter;

	if ( lower == 'd' ) {
		regex_class_add ( plain, '0', '9' );
	} else if ( lower == 'w' ) {
		regex_class_add ( plain, '0', '9' );
		regex_class_add ( plain, 'A', 'Z' );
		regex_class_add ( plain, '_', '_' );
		regex_class_add ( plain, 'a', 'z' );
	} else {
		regex_class_add ( plain, 0x09, 0x0D );
		regex_class_add ( plain, 0x20, 0x20 );
		regex_class_add ( plain, 0xA0, 0xA0 );
		regex_class_add ( plain, 0x1680, 0x1680 );
		regex_class_add ( plain, 0x2000, 0x200A );
		regex_class_add ( plain, 0x2028, 0x2029 );
		regex_class_add ( plain, 0x202F, 0x202F );
		regex_class_add ( plain, 0x205F, 0x205F );
		regex_class_add ( plain, 0x3000, 0x3000 );
		regex_class_add ( plain, 0xFEFF, 0xFEFF );
	}

	if ( lower == letter ) {
		for ( int32_t i = 0; i < plain.ranges.count ( ); i++ )
			into.ranges.push ( plain.ranges [ i ] );

		return;
	}

	uint32_t next = 0;

	for ( int32_t i = 0; i + 1 < plain.ranges.count ( ); i += 2 ) {
		if ( plain.ranges [ i ] > next )
			regex_class_add ( into, next, plain.ranges [ i ] - 1 );

		next = plain.ranges [ i + 1 ] + 1;
	}

	regex_class_add ( into, next, 0x10FFFF );
}

bool base::regex_class_property ( regex_parser& p, regex_class& into ) {
	bool negate = p.source [ p.at ] == 'P';
	writer name;
	list < uint32_t > ranges;

	p.at++;

	if ( p.at >= p.size || p.source [ p.at ] != '{' )
		return regex_fail ( p, "Invalid property name" );

	p.at++;

	while ( p.at < p.size && p.source [ p.at ] != '}' )
		name.letter ( p.source [ p.at++ ] );

	if ( p.at >= p.size || !unicode_ranges ( name.size ( ) ? name.get ( ) : "", ranges ) )
		return regex_fail ( p, "Invalid property name" );

	p.at++;

	for ( int32_t i = 2; i + 1 < ranges.count ( ); i += 2 ) {
		for ( int32_t k = i; k >= 2 && ranges [ k - 2 ] > ranges [ k ]; k -= 2 ) {
			uint32_t low = ranges [ k ];
			uint32_t high = ranges [ k + 1 ];

			ranges [ k ] = ranges [ k - 2 ];
			ranges [ k + 1 ] = ranges [ k - 1 ];
			ranges [ k - 2 ] = low;
			ranges [ k - 1 ] = high;
		}
	}

	if ( !negate ) {
		for ( int32_t i = 0; i < ranges.count ( ); i++ )
			into.ranges.push ( ranges [ i ] );

		return true;
	}

	uint32_t next = 0;

	for ( int32_t i = 0; i + 1 < ranges.count ( ); i += 2 ) {
		if ( ranges [ i ] > next )
			regex_class_add ( into, next, ranges [ i ] - 1 );

		if ( ranges [ i + 1 ] + 1 > next )
			next = ranges [ i + 1 ] + 1;
	}

	if ( next <= 0x10FFFF )
		regex_class_add ( into, next, 0x10FFFF );

	return true;
}

bool base::regex_class_has ( const regex_class& in, uint32_t code, bool ignore_case ) {
	uint32_t tries [ 3 ] = { code, ignore_case ? regex_fold ( code ) : code, ignore_case ? regex_unfold ( code ) : code };
	bool found = false;

	for ( int32_t t = 0; t < 3 && !found; t++ )
		found = regex_ranges_have ( in, tries [ t ] );

	return found != in.negated;
}

bool base::regex_ranges_have ( const regex_class& in, uint32_t code ) {
	if ( !in.sorted ) {
		for ( int32_t i = 0; i + 1 < in.ranges.count ( ); i += 2 )
			if ( code >= in.ranges [ i ] && code <= in.ranges [ i + 1 ] )
				return true;

		return false;
	}

	int32_t low = 0;
	int32_t high = in.ranges.count ( ) / 2 - 1;

	while ( low <= high ) {
		int32_t middle = ( low + high ) / 2;

		if ( code < in.ranges [ middle * 2 ] )
			high = middle - 1;
		else if ( code > in.ranges [ middle * 2 + 1 ] )
			low = middle + 1;
		else
			return true;
	}

	return false;
}

void base::regex_class_tidy ( regex_class& in ) {
	int32_t pairs = in.ranges.count ( ) / 2;

	for ( int32_t i = 1; i < pairs; i++ ) {
		for ( int32_t k = i; k > 0 && in.ranges [ k * 2 - 2 ] > in.ranges [ k * 2 ]; k-- ) {
			uint32_t low = in.ranges [ k * 2 ];
			uint32_t high = in.ranges [ k * 2 + 1 ];

			in.ranges [ k * 2 ] = in.ranges [ k * 2 - 2 ];
			in.ranges [ k * 2 + 1 ] = in.ranges [ k * 2 - 1 ];
			in.ranges [ k * 2 - 2 ] = low;
			in.ranges [ k * 2 - 1 ] = high;
		}
	}

	list < uint32_t > merged;

	for ( int32_t i = 0; i < pairs; i++ ) {
		uint32_t low = in.ranges [ i * 2 ];
		uint32_t high = in.ranges [ i * 2 + 1 ];
		int32_t last = merged.count ( ) - 1;

		if ( last > 0 && low <= merged [ last ] + 1 ) {
			if ( high > merged [ last ] )
				merged [ last ] = high;

			continue;
		}

		merged.push ( low );
		merged.push ( high );
	}

	in.ranges = merged;
	in.sorted = true;
}

uint32_t base::regex_lower ( uint32_t code, bool ascii ) {
	if ( ascii )
		return code >= 'A' && code <= 'Z' ? code + 32 : code;

	return unicode_case ( code, false );
}

uint32_t base::regex_upper ( uint32_t code, bool ascii ) {
	if ( ascii )
		return code >= 'a' && code <= 'z' ? code - 32 : code;

	return unicode_case ( code, true );
}

bool base::regex_same_code ( const regex_run& r, uint32_t a, uint32_t b, int32_t mode ) {
	if ( a == b )
		return true;

	if ( !r.re->python )
		return r.re->ignore_case && regex_fold ( a ) == regex_fold ( b );

	if ( ( mode & regex_mode_fold ) == 0 )
		return false;

	bool ascii = r.re->raw || ( mode & regex_mode_ascii ) != 0;
	uint32_t low_a = regex_lower ( a, ascii );
	uint32_t low_b = regex_lower ( b, ascii );

	return low_a == low_b || regex_upper ( low_a, ascii ) == regex_upper ( low_b, ascii );
}

bool base::regex_class_match ( const regex_run& r, const regex_class& in, uint32_t code, int32_t mode ) {
	if ( !r.re->python )
		return regex_class_has ( in, code, r.re->ignore_case );

	if ( ( mode & regex_mode_fold ) == 0 )
		return regex_ranges_have ( in, code ) != in.negated;

	bool ascii = r.re->raw || ( mode & regex_mode_ascii ) != 0;
	uint32_t lower = regex_lower ( code, ascii );
	uint32_t tries [ 4 ] = { code, lower, regex_upper ( code, ascii ), regex_upper ( lower, ascii ) };
	bool found = false;

	for ( int32_t t = 0; t < 4 && !found; t++ )
		found = regex_ranges_have ( in, tries [ t ] );

	return found != in.negated;
}

bool base::regex_word_char ( const regex_run& r, uint32_t code, int32_t mode ) {
	if ( !r.re->python || r.re->raw || ( mode & regex_mode_ascii ) || r.re->word < 0 )
		return regex_is_word ( code );

	return code == '_' || regex_ranges_have ( r.re->classes [ r.re->word ], code );
}

bool base::regex_line_break ( const regex_run& r, uint32_t code ) {
	if ( r.re->python )
		return code == '\n';

	return code == '\n' || code == '\r' || code == 0x2028 || code == 0x2029;
}

bool base::regex_step_back ( const regex_run& r, int32_t sp, int32_t count, int32_t& out ) {
	if ( r.re->raw ) {
		out = sp - count;

		return out >= 0;
	}

	int32_t at = sp;

	for ( int32_t i = 0; i < count; i++ ) {
		if ( at <= 0 )
			return false;

		at--;

		while ( at > 0 && ( static_cast < uint8_t > ( r.text [ at ] ) & 0xC0 ) == 0x80 )
			at--;
	}

	out = at;

	return true;
}

bool base::regex_fail ( regex_parser& p, const char* message ) {
	if ( !p.failed )
		p.error->add ( message );

	p.failed = true;

	return false;
}

int32_t base::regex_node_add ( regex_parser& p, regex_node_kind kind ) {
	regex_node& made = p.nodes.emplace ( );

	made.kind = kind;

	return p.nodes.count ( ) - 1;
}

uint32_t base::regex_peek ( const regex_parser& p, int32_t& size ) {
	uint32_t code = 0;

	size = 0;

	if ( p.at >= p.size )
		return 0;

	size = next_code ( p.source + p.at, code );

	if ( size <= 0 ) {
		size = 1;
		code = static_cast < uint8_t > ( p.source [ p.at ] );
	}

	return code;
}

bool base::regex_hex ( regex_parser& p, int32_t digits, uint32_t& out ) {
	uint32_t made = 0;

	for ( int32_t i = 0; i < digits; i++ ) {
		char one = p.at + i < p.size ? p.source [ p.at + i ] : 0;
		int32_t digit = one >= '0' && one <= '9' ? one - '0' : one >= 'a' && one <= 'f' ? one - 'a' + 10 : one >= 'A' && one <= 'F' ? one - 'A' + 10 : -1;

		if ( digit < 0 )
			return false;

		made = made * 16 + static_cast < uint32_t > ( digit );
	}

	p.at += digits;
	out = made;

	return true;
}

bool base::regex_escape_code ( regex_parser& p, uint32_t& out, bool in_class ) {
	char letter = p.source [ p.at ];

	p.at++;

	switch ( letter ) {
		case 'n':
			out = 10;
			return true;
		case 'r':
			out = 13;
			return true;
		case 't':
			out = 9;
			return true;
		case 'v':
			out = 11;
			return true;
		case 'f':
			out = 12;
			return true;
		case '0':
			out = 0;
			return true;
		case 'b':
			out = in_class ? 8 : 'b';
			return true;
		case 'x':
			if ( !regex_hex ( p, 2, out ) )
				out = 'x';

			return true;
		case 'u':
			if ( p.at < p.size && p.source [ p.at ] == '{' ) {
				int32_t start = p.at;
				uint32_t made = 0;
				bool any = false;

				p.at++;

				while ( p.at < p.size && p.source [ p.at ] != '}' ) {
					uint32_t digit = 0;

					if ( !regex_hex ( p, 1, digit ) ) {
						p.at = start;
						out = 'u';

						return true;
					}

					made = made * 16 + digit;
					any = true;
				}

				if ( !any || p.at >= p.size || made > 0x10FFFF ) {
					p.at = start;
					out = 'u';

					return true;
				}

				p.at++;
				out = made;

				return true;
			}

			if ( !regex_hex ( p, 4, out ) )
				out = 'u';

			return true;
		case 'c': {
			char next = p.at < p.size ? p.source [ p.at ] : 0;

			if ( ( next >= 'a' && next <= 'z' ) || ( next >= 'A' && next <= 'Z' ) ) {
				p.at++;
				out = static_cast < uint32_t > ( next ) % 32;
			} else {
				p.at--;
				out = '\\';
			}

			return true;
		}
		default: {
			int32_t size = 0;

			p.at--;
			out = regex_peek ( p, size );
			p.at += size;

			return true;
		}
	}
}

int32_t base::regex_parse_class ( regex_parser& p ) {
	int32_t index = p.classes.count ( );

	p.classes.emplace ( );
	p.at++;

	if ( p.at < p.size && p.source [ p.at ] == '^' ) {
		p.classes [ index ].negated = true;
		p.at++;
	}

	for ( ;; ) {
		if ( p.at >= p.size )
			return regex_fail ( p, "Unterminated character class" ) ? -1 : -1;

		if ( p.source [ p.at ] == ']' )
			break;

		uint32_t low = 0;
		bool named = false;

		if ( p.source [ p.at ] == '\\' ) {
			p.at++;

			if ( p.at >= p.size )
				return regex_fail ( p, "\\ at end of pattern" ) ? -1 : -1;

			char letter = p.source [ p.at ];

			if ( letter == 'd' || letter == 'D' || letter == 'w' || letter == 'W' || letter == 's' || letter == 'S' ) {
				regex_class_named ( p.classes [ index ], letter );
				p.at++;
				named = true;
			} else if ( p.unicode && ( letter == 'p' || letter == 'P' ) ) {
				if ( !regex_class_property ( p, p.classes [ index ] ) )
					return -1;

				named = true;
			} else {
				regex_escape_code ( p, low, true );
			}
		} else {
			int32_t size = 0;

			low = regex_peek ( p, size );
			p.at += size;
		}

		if ( named )
			continue;

		if ( p.at + 1 < p.size && p.source [ p.at ] == '-' && p.source [ p.at + 1 ] != ']' ) {
			uint32_t high = 0;

			p.at++;

			if ( p.source [ p.at ] == '\\' ) {
				p.at++;

				if ( p.at >= p.size )
					return regex_fail ( p, "\\ at end of pattern" ) ? -1 : -1;

				char letter = p.source [ p.at ];

				if ( letter == 'd' || letter == 'D' || letter == 'w' || letter == 'W' || letter == 's' || letter == 'S' ) {
					regex_class_add ( p.classes [ index ], low, low );
					regex_class_add ( p.classes [ index ], '-', '-' );
					regex_class_named ( p.classes [ index ], letter );
					p.at++;
					continue;
				}

				regex_escape_code ( p, high, true );
			} else {
				int32_t size = 0;

				high = regex_peek ( p, size );
				p.at += size;
			}

			if ( high < low )
				return regex_fail ( p, "Range out of order in character class" ) ? -1 : -1;

			regex_class_add ( p.classes [ index ], low, high );
			continue;
		}

		regex_class_add ( p.classes [ index ], low, low );
	}

	p.at++;

	int32_t made = regex_node_add ( p, regex_node_kind::CLASS );

	p.nodes [ made ].index = index;

	return made;
}

int32_t base::regex_parse_atom ( regex_parser& p ) {
	if ( ++p.depth > 200 )
		return regex_fail ( p, "Pattern is too deeply nested" ) ? -1 : -1;

	char one = p.source [ p.at ];
	int32_t made = -1;

	if ( one == '^' || one == '$' || one == '.' ) {
		p.at++;
		made = regex_node_add ( p, one == '^' ? regex_node_kind::BEGIN : one == '$' ? regex_node_kind::END : regex_node_kind::ANY );
	} else if ( one == '(' ) {
		int32_t index = -1;
		bool look = false;
		bool behind = false;
		bool negate = false;

		p.at++;

		if ( base::starts ( p.source + p.at, "?:" ) ) {
			p.at += 2;
		} else if ( base::starts ( p.source + p.at, "?=" ) || base::starts ( p.source + p.at, "?!" ) ) {
			look = true;
			negate = p.source [ p.at + 1 ] == '!';
			p.at += 2;
		} else if ( base::starts ( p.source + p.at, "?<=" ) || base::starts ( p.source + p.at, "?<!" ) ) {
			look = true;
			behind = true;
			negate = p.source [ p.at + 2 ] == '!';
			p.at += 3;
		} else if ( base::starts ( p.source + p.at, "?<" ) ) {
			int32_t start = p.at + 2;
			int32_t end = start;

			while ( end < p.size && ( regex_is_word ( static_cast < uint8_t > ( p.source [ end ] ) ) || p.source [ end ] == '$' ) )
				end++;

			if ( end == start || end >= p.size || p.source [ end ] != '>' || ( p.source [ start ] >= '0' && p.source [ start ] <= '9' ) )
				return regex_fail ( p, "Invalid capture group name" ) ? -1 : -1;

			text name ( p.source + start, end - start );

			for ( const text& each : p.names )
				if ( each.size == name.size && each.size > 0 && base::same ( each.get ( ), name.get ( ), name.size ) )
					return regex_fail ( p, "Duplicate capture group name" ) ? -1 : -1;

			index = ++p.groups;
			p.names.push ( name );
			p.at = end + 1;
		} else if ( p.at < p.size && p.source [ p.at ] == '?' ) {
			return regex_fail ( p, "Invalid group" ) ? -1 : -1;
		} else {
			index = ++p.groups;
			p.names.push ( text ( ) );
		}

		int32_t inner = regex_parse_alternate ( p );

		if ( inner < 0 )
			return -1;

		if ( p.at >= p.size || p.source [ p.at ] != ')' )
			return regex_fail ( p, "Unterminated group" ) ? -1 : -1;

		p.at++;

		if ( look ) {
			made = regex_node_add ( p, regex_node_kind::LOOK );
			p.nodes [ made ].behind = behind;
			p.nodes [ made ].negate = negate;
		} else {
			made = regex_node_add ( p, regex_node_kind::GROUP );
			p.nodes [ made ].index = index;
		}

		p.nodes [ made ].kids.push ( inner );
	} else if ( one == ')' ) {
		return regex_fail ( p, "Unmatched ')'" ) ? -1 : -1;
	} else if ( one == '[' ) {
		made = regex_parse_class ( p );
	} else if ( one == '*' || one == '+' || one == '?' ) {
		return regex_fail ( p, "Nothing to repeat" ) ? -1 : -1;
	} else if ( one == '{' ) {
		int32_t start = p.at;
		int32_t least = 0;
		int32_t most = 0;

		if ( regex_parse_count ( p, least, most ) ) {
			p.at = start;

			return regex_fail ( p, "Nothing to repeat" ) ? -1 : -1;
		}

		p.at++;
		made = regex_node_add ( p, regex_node_kind::CHAR );
		p.nodes [ made ].code = '{';
	} else if ( one == '\\' ) {
		p.at++;

		if ( p.at >= p.size )
			return regex_fail ( p, "\\ at end of pattern" ) ? -1 : -1;

		char letter = p.source [ p.at ];

		if ( letter == 'd' || letter == 'D' || letter == 'w' || letter == 'W' || letter == 's' || letter == 'S' ) {
			int32_t index = p.classes.count ( );

			regex_class_named ( p.classes.emplace ( ), letter );
			p.at++;
			made = regex_node_add ( p, regex_node_kind::CLASS );
			p.nodes [ made ].index = index;
		} else if ( p.unicode && ( letter == 'p' || letter == 'P' ) ) {
			int32_t index = p.classes.count ( );

			p.classes.emplace ( );

			if ( !regex_class_property ( p, p.classes [ index ] ) )
				return -1;

			made = regex_node_add ( p, regex_node_kind::CLASS );
			p.nodes [ made ].index = index;
		} else if ( letter == 'b' || letter == 'B' ) {
			p.at++;
			made = regex_node_add ( p, letter == 'b' ? regex_node_kind::WORD_EDGE : regex_node_kind::NOT_WORD_EDGE );
		} else if ( letter >= '1' && letter <= '9' ) {
			int32_t number = 0;

			while ( p.at < p.size && p.source [ p.at ] >= '0' && p.source [ p.at ] <= '9' && number < 100000 )
				number = number * 10 + ( p.source [ p.at++ ] - '0' );

			made = regex_node_add ( p, regex_node_kind::BACKREF );
			p.nodes [ made ].index = number;
		} else if ( letter == 'k' && p.at + 1 < p.size && p.source [ p.at + 1 ] == '<' ) {
			int32_t start = p.at + 2;
			int32_t end = start;

			while ( end < p.size && p.source [ end ] != '>' )
				end++;

			if ( end >= p.size || end == start )
				return regex_fail ( p, "Invalid named reference" ) ? -1 : -1;

			made = regex_node_add ( p, regex_node_kind::NAMED_BACKREF );
			p.nodes [ made ].name = text ( p.source + start, end - start );
			p.at = end + 1;
		} else {
			uint32_t code = 0;

			regex_escape_code ( p, code, false );
			made = regex_node_add ( p, regex_node_kind::CHAR );
			p.nodes [ made ].code = code;
		}
	} else {
		int32_t size = 0;
		uint32_t code = regex_peek ( p, size );

		p.at += size;
		made = regex_node_add ( p, regex_node_kind::CHAR );
		p.nodes [ made ].code = code;
	}

	p.depth--;

	return made;
}

bool base::regex_parse_count ( regex_parser& p, int32_t& least, int32_t& most ) {
	int32_t at = p.at + 1;
	int64_t low = 0;
	int64_t high = -1;
	bool digits = false;

	while ( at < p.size && p.source [ at ] >= '0' && p.source [ at ] <= '9' ) {
		low = low * 10 + ( p.source [ at++ ] - '0' );
		digits = true;

		if ( low > 1000000000 )
			low = 1000000000;
	}

	if ( !digits )
		return false;

	if ( at < p.size && p.source [ at ] == ',' ) {
		at++;

		if ( at < p.size && p.source [ at ] >= '0' && p.source [ at ] <= '9' ) {
			high = 0;

			while ( at < p.size && p.source [ at ] >= '0' && p.source [ at ] <= '9' ) {
				high = high * 10 + ( p.source [ at++ ] - '0' );

				if ( high > 1000000000 )
					high = 1000000000;
			}
		}
	} else {
		high = low;
	}

	if ( at >= p.size || p.source [ at ] != '}' )
		return false;

	p.at = at + 1;
	least = static_cast < int32_t > ( low );
	most = static_cast < int32_t > ( high );

	return true;
}

int32_t base::regex_parse_repeat ( regex_parser& p ) {
	int32_t atom = regex_parse_atom ( p );

	if ( atom < 0 )
		return -1;

	bool repeated = false;

	while ( p.at < p.size ) {
		char one = p.source [ p.at ];
		int32_t least = 0;
		int32_t most = -1;

		if ( one == '*' ) {
			p.at++;
		} else if ( one == '+' ) {
			least = 1;
			p.at++;
		} else if ( one == '?' ) {
			most = 1;
			p.at++;
		} else if ( one != '{' || !regex_parse_count ( p, least, most ) ) {
			break;
		}

		regex_node_kind kind = p.nodes [ atom ].kind;

		if ( repeated || kind == regex_node_kind::BEGIN || kind == regex_node_kind::END || kind == regex_node_kind::WORD_EDGE || kind == regex_node_kind::NOT_WORD_EDGE || ( kind == regex_node_kind::LOOK && p.nodes [ atom ].behind ) )
			return regex_fail ( p, "Nothing to repeat" ) ? -1 : -1;

		if ( most >= 0 && most < least )
			return regex_fail ( p, "numbers out of order in {} quantifier" ) ? -1 : -1;

		bool greedy = true;

		if ( p.at < p.size && p.source [ p.at ] == '?' ) {
			greedy = false;
			p.at++;
		}

		int32_t made = regex_node_add ( p, regex_node_kind::REPEAT );

		p.nodes [ made ].least = least;
		p.nodes [ made ].most = most;
		p.nodes [ made ].greedy = greedy;
		p.nodes [ made ].kids.push ( atom );
		atom = made;
		repeated = true;
	}

	return atom;
}

int32_t base::regex_parse_concat ( regex_parser& p ) {
	int32_t made = regex_node_add ( p, regex_node_kind::CONCAT );

	while ( !p.failed && p.at < p.size && p.source [ p.at ] != '|' && p.source [ p.at ] != ')' ) {
		int32_t one = regex_parse_repeat ( p );

		if ( one < 0 )
			return -1;

		p.nodes [ made ].kids.push ( one );
	}

	return p.failed ? -1 : made;
}

int32_t base::regex_parse_alternate ( regex_parser& p ) {
	int32_t first = regex_parse_concat ( p );

	if ( first < 0 || p.at >= p.size || p.source [ p.at ] != '|' )
		return first;

	int32_t made = regex_node_add ( p, regex_node_kind::ALTERNATE );

	p.nodes [ made ].kids.push ( first );

	while ( !p.failed && p.at < p.size && p.source [ p.at ] == '|' ) {
		p.at++;

		int32_t next = regex_parse_concat ( p );

		if ( next < 0 )
			return -1;

		p.nodes [ made ].kids.push ( next );
	}

	return made;
}

bool base::regex_emit ( regex& out, const regex_parser& p, int32_t node, writer& error ) {
	const regex_node& made = p.nodes [ node ];

	if ( out.code.count ( ) > 400000 ) {
		error.add ( "Regular expression too large" );

		return false;
	}

	switch ( made.kind ) {
		case regex_node_kind::EMPTY:
			return true;
		case regex_node_kind::CHAR:
		case regex_node_kind::ANY:
		case regex_node_kind::CLASS:
		case regex_node_kind::BEGIN:
		case regex_node_kind::END:
		case regex_node_kind::WORD_EDGE:
		case regex_node_kind::NOT_WORD_EDGE:
		case regex_node_kind::BEGIN_TEXT:
		case regex_node_kind::END_TEXT: {
			regex_op& op = out.code.emplace ( );
			regex_op_kind kinds [ 7 ] = { regex_op_kind::CHAR, regex_op_kind::ANY, regex_op_kind::CLASS, regex_op_kind::BEGIN, regex_op_kind::END, regex_op_kind::WORD_EDGE, regex_op_kind::NOT_WORD_EDGE };

			op.kind = made.kind == regex_node_kind::BEGIN_TEXT ? regex_op_kind::BEGIN_TEXT : made.kind == regex_node_kind::END_TEXT ? regex_op_kind::END_TEXT : kinds [ static_cast < int32_t > ( made.kind ) - 1 ];
			op.a = made.kind == regex_node_kind::CLASS ? made.index : static_cast < int32_t > ( made.code );
			op.mode = made.mode;

			return true;
		}
		case regex_node_kind::ATOMIC: {
			int32_t at = out.code.count ( );

			out.code.emplace ( ).kind = regex_op_kind::ATOMIC;

			if ( !regex_emit ( out, p, made.kids [ 0 ], error ) )
				return false;

			out.code.emplace ( ).kind = regex_op_kind::LOOK_END;
			out.code [ at ].b = out.code.count ( );

			return true;
		}
		case regex_node_kind::CONDITION: {
			int32_t at = out.code.count ( );

			out.code.emplace ( ).kind = regex_op_kind::CONDITION;
			out.code [ at ].a = made.index;

			if ( !regex_emit ( out, p, made.kids [ 0 ], error ) )
				return false;

			int32_t jump = out.code.count ( );

			out.code.emplace ( ).kind = regex_op_kind::JUMP;
			out.code [ at ].b = out.code.count ( );

			if ( made.kids.count ( ) > 1 && !regex_emit ( out, p, made.kids [ 1 ], error ) )
				return false;

			out.code [ jump ].a = out.code.count ( );

			return true;
		}
		case regex_node_kind::GROUP:
			if ( made.index >= 0 ) {
				regex_op& open = out.code.emplace ( );

				open.kind = regex_op_kind::SAVE;
				open.a = made.index * 2;
			}

			if ( !regex_emit ( out, p, made.kids [ 0 ], error ) )
				return false;

			if ( made.index >= 0 ) {
				regex_op& close = out.code.emplace ( );

				close.kind = regex_op_kind::SAVE;
				close.a = made.index * 2 + 1;
			}

			return true;
		case regex_node_kind::CONCAT:
			for ( int32_t kid : made.kids )
				if ( !regex_emit ( out, p, kid, error ) )
					return false;

			return true;
		case regex_node_kind::ALTERNATE: {
			list < int32_t > ends;

			for ( int32_t i = 0; i < made.kids.count ( ); i++ ) {
				int32_t split = -1;

				if ( i + 1 < made.kids.count ( ) ) {
					split = out.code.count ( );
					out.code.emplace ( ).kind = regex_op_kind::SPLIT;
					out.code [ split ].a = split + 1;
				}

				if ( !regex_emit ( out, p, made.kids [ i ], error ) )
					return false;

				if ( split >= 0 ) {
					ends.push ( out.code.count ( ) );
					out.code.emplace ( ).kind = regex_op_kind::JUMP;
					out.code [ split ].b = out.code.count ( );
				}
			}

			for ( int32_t at : ends )
				out.code [ at ].a = out.code.count ( );

			return true;
		}
		case regex_node_kind::REPEAT: {
			int32_t atomic = -1;

			if ( made.possessive ) {
				atomic = out.code.count ( );
				out.code.emplace ( ).kind = regex_op_kind::ATOMIC;
			}

			if ( !regex_emit_repeat ( out, p, made, error ) )
				return false;

			if ( atomic >= 0 ) {
				out.code.emplace ( ).kind = regex_op_kind::LOOK_END;
				out.code [ atomic ].b = out.code.count ( );
			}

			return true;
		}
		case regex_node_kind::BACKREF:
		case regex_node_kind::NAMED_BACKREF: {
			int32_t index = made.index;

			if ( made.kind == regex_node_kind::NAMED_BACKREF ) {
				index = -1;

				for ( int32_t i = 1; i < p.names.count ( ); i++ )
					if ( p.names [ i ].size == made.name.size && base::same ( p.names [ i ].get ( ), made.name.get ( ), made.name.size ) )
						index = i;

				if ( index < 0 ) {
					error.add ( "Invalid named capture referenced" );

					return false;
				}
			}

			regex_op& op = out.code.emplace ( );

			op.mode = made.mode;

			if ( index > p.groups ) {
				op.kind = regex_op_kind::CHAR;
				op.a = index;
			} else {
				op.kind = regex_op_kind::BACKREF;
				op.a = index;
			}

			return true;
		}
		case regex_node_kind::LOOK: {
			int32_t at = out.code.count ( );
			regex_op& look = out.code.emplace ( );

			look.kind = regex_op_kind::LOOK;
			look.behind = made.behind;
			look.negate = made.negate;
			look.c = p.python && made.behind ? made.least : -1;

			if ( !regex_emit ( out, p, made.kids [ 0 ], error ) )
				return false;

			out.code.emplace ( ).kind = regex_op_kind::LOOK_END;
			out.code [ at ].b = out.code.count ( );

			return true;
		}
	}

	return true;
}

bool base::regex_emit_repeat ( regex& out, const regex_parser& p, const regex_node& made, writer& error ) {
	int32_t register_base = 2 * ( p.groups + 1 );

	if ( p.python && ( made.least > regex_unrolled_limit || made.most > regex_unrolled_limit ) ) {
		int32_t count = register_base + out.registers++;
		int32_t mark = register_base + out.registers++;
		regex_op& zero = out.code.emplace ( );

		zero.kind = regex_op_kind::COUNT_ZERO;
		zero.a = count;

		int32_t loop = out.code.count ( );
		regex_op& head = out.code.emplace ( );

		head.kind = regex_op_kind::COUNT_LOOP;
		head.a = count;
		head.c = made.least;
		head.d = made.most;
		head.negate = !made.greedy;

		regex_op& start = out.code.emplace ( );

		start.kind = regex_op_kind::PROGRESS;
		start.a = mark;

		if ( !regex_emit ( out, p, made.kids [ 0 ], error ) )
			return false;

		regex_op& check = out.code.emplace ( );

		check.kind = regex_op_kind::COUNT_CHECK;
		check.a = mark;
		check.c = count;
		check.d = made.least;

		regex_op& next = out.code.emplace ( );

		next.kind = regex_op_kind::COUNT_NEXT;
		next.a = count;
		next.b = loop;
		out.code [ loop ].b = out.code.count ( );

		return true;
	}

	if ( made.least > regex_repeat_limit || made.most > regex_repeat_limit ) {
		error.add ( "Quantifier is too large" );

		return false;
	}

	for ( int32_t i = 0; i < made.least; i++ )
		if ( !regex_emit ( out, p, made.kids [ 0 ], error ) )
			return false;

	if ( made.most < 0 ) {
		int32_t slot = register_base + out.registers++;
		int32_t loop = out.code.count ( );

		out.code.emplace ( ).kind = regex_op_kind::SPLIT;

		regex_op& mark = out.code.emplace ( );

		mark.kind = regex_op_kind::PROGRESS;
		mark.a = slot;

		if ( !regex_emit ( out, p, made.kids [ 0 ], error ) )
			return false;

		regex_op& check = out.code.emplace ( );

		check.kind = regex_op_kind::CHECK;
		check.a = slot;

		regex_op& back = out.code.emplace ( );

		back.kind = regex_op_kind::JUMP;
		back.a = loop;
		out.code [ loop ].a = made.greedy ? loop + 1 : out.code.count ( );
		out.code [ loop ].b = made.greedy ? out.code.count ( ) : loop + 1;

		return true;
	}

	list < int32_t > splits;

	for ( int32_t i = made.least; i < made.most; i++ ) {
		splits.push ( out.code.count ( ) );
		out.code.emplace ( ).kind = regex_op_kind::SPLIT;

		if ( !regex_emit ( out, p, made.kids [ 0 ], error ) )
			return false;
	}

	for ( int32_t at : splits ) {
		out.code [ at ].a = made.greedy ? at + 1 : out.code.count ( );
		out.code [ at ].b = made.greedy ? out.code.count ( ) : at + 1;
	}

	return true;
}

bool base::regex_compile ( const char* pattern, const char* flags, regex& out, writer& error ) {
	out = regex ( );

	for ( int32_t i = 0; flags && flags [ i ]; i++ ) {
		bool* which = flags [ i ] == 'g' ? &out.global : flags [ i ] == 'i' ? &out.ignore_case : flags [ i ] == 'm' ? &out.multiline : flags [ i ] == 's' ? &out.dot_all : flags [ i ] == 'y' ? &out.sticky : flags [ i ] == 'u' ? &out.unicode : flags [ i ] == 'd' ? &out.indices : nullptr;

		if ( !which || *which ) {
			error.add ( "Invalid flags supplied to RegExp constructor '" ).add ( flags ).add ( "'" );

			return false;
		}

		*which = true;
	}

	regex_parser p;

	p.source = pattern ? pattern : "";
	p.size = static_cast < int32_t > ( length ( p.source ) );
	p.error = &error;
	p.unicode = out.unicode;
	p.names.push ( text ( ) );

	int32_t root = regex_parse_alternate ( p );

	if ( !p.failed && p.at < p.size )
		regex_fail ( p, "Unmatched ')'" );

	if ( p.failed || root < 0 )
		return false;

	out.groups = p.groups;
	out.names = p.names;
	out.classes = p.classes;
	out.code.emplace ( ).kind = regex_op_kind::SAVE;

	if ( !regex_emit ( out, p, root, error ) )
		return false;

	regex_op& close = out.code.emplace ( );

	close.kind = regex_op_kind::SAVE;
	close.a = 1;
	out.code.emplace ( ).kind = regex_op_kind::MATCH;

	return true;
}

uint32_t base::regex_code_at ( const regex_run& r, int32_t sp, int32_t& size ) {
	uint32_t code = 0;

	size = 0;

	if ( sp >= r.size )
		return 0;

	if ( r.text [ sp ] == 0 || r.re->raw ) {
		size = 1;

		return static_cast < uint8_t > ( r.text [ sp ] );
	}

	size = next_code ( r.text + sp, code );

	if ( size <= 0 || sp + size > r.size ) {
		size = 1;
		code = static_cast < uint8_t > ( r.text [ sp ] );
	}

	return code;
}

uint32_t base::regex_code_before ( const regex_run& r, int32_t sp ) {
	int32_t start = sp - 1;
	int32_t size = 0;

	while ( !r.re->raw && start > 0 && sp - start < 4 && ( static_cast < uint8_t > ( r.text [ start ] ) & 0xC0 ) == 0x80 )
		start--;

	return regex_code_at ( r, start, size );
}

bool base::regex_backref ( const regex_run& r, int32_t from, int32_t to, int32_t& sp, int32_t mode ) {
	int32_t at = sp;

	while ( from < to ) {
		int32_t want_size = 0;
		int32_t have_size = 0;
		uint32_t want = regex_code_at ( r, from, want_size );
		uint32_t have = regex_code_at ( r, at, have_size );

		if ( have_size == 0 || !regex_same_code ( r, want, have, mode ) )
			return false;

		from += want_size;
		at += have_size;
	}

	sp = at;

	return true;
}

bool base::regex_match_at ( regex_run& r, int32_t pc, int32_t sp, list < int32_t >& slots, int32_t target ) {
	list < regex_frame > stack;
	const regex& re = *r.re;

	for ( ;; ) {
		if ( --r.budget < 0 ) {
			r.exhausted = true;

			return false;
		}

		const regex_op& op = re.code [ pc ];
		bool failed = false;

		switch ( op.kind ) {
			case regex_op_kind::CHAR: {
				int32_t size = 0;
				uint32_t code = regex_code_at ( r, sp, size );
				uint32_t want = static_cast < uint32_t > ( op.a );

				if ( size == 0 || !regex_same_code ( r, code, want, op.mode ) ) {
					failed = true;
				} else {
					sp += size;
					pc++;
				}

				break;
			}
			case regex_op_kind::ANY: {
				int32_t size = 0;
				uint32_t code = regex_code_at ( r, sp, size );

				if ( size == 0 || ( !re.dot_all && ( op.mode & regex_mode_dot_all ) == 0 && regex_line_break ( r, code ) ) ) {
					failed = true;
				} else {
					sp += size;
					pc++;
				}

				break;
			}
			case regex_op_kind::CLASS: {
				int32_t size = 0;
				uint32_t code = regex_code_at ( r, sp, size );

				if ( size == 0 || !regex_class_match ( r, re.classes [ op.a ], code, op.mode ) ) {
					failed = true;
				} else {
					sp += size;
					pc++;
				}

				break;
			}
			case regex_op_kind::BEGIN: {
				bool lines = re.multiline || ( op.mode & regex_mode_lines ) != 0;

				if ( sp == 0 || ( lines && regex_line_break ( r, regex_code_before ( r, sp ) ) ) )
					pc++;
				else
					failed = true;

				break;
			}
			case regex_op_kind::END: {
				int32_t size = 0;
				uint32_t after = regex_code_at ( r, sp, size );
				bool lines = re.multiline || ( op.mode & regex_mode_lines ) != 0;
				bool last_break = re.python && sp == r.size - 1 && r.text [ sp ] == '\n';

				if ( sp >= r.size || last_break || ( lines && regex_line_break ( r, after ) ) )
					pc++;
				else
					failed = true;

				break;
			}
			case regex_op_kind::BEGIN_TEXT:
			case regex_op_kind::END_TEXT:
				if ( op.kind == regex_op_kind::BEGIN_TEXT ? sp == 0 : sp >= r.size )
					pc++;
				else
					failed = true;

				break;
			case regex_op_kind::WORD_EDGE:
			case regex_op_kind::NOT_WORD_EDGE: {
				int32_t size = 0;
				bool before = sp > 0 && regex_word_char ( r, regex_code_before ( r, sp ), op.mode );
				bool after = sp < r.size && regex_word_char ( r, regex_code_at ( r, sp, size ), op.mode );
				bool edge = before != after;

				if ( edge == ( op.kind == regex_op_kind::WORD_EDGE ) )
					pc++;
				else
					failed = true;

				break;
			}
			case regex_op_kind::SAVE:
			case regex_op_kind::PROGRESS:
				if ( op.kind == regex_op_kind::SAVE && re.last >= 0 && op.a > 1 && ( op.a & 1 ) )
					regex_keep ( stack, slots, re.last, op.a / 2 );

				regex_keep ( stack, slots, op.a, sp );
				pc++;
				break;
			case regex_op_kind::CHECK:
				if ( slots [ op.a ] == sp )
					failed = true;
				else
					pc++;

				break;
			case regex_op_kind::COUNT_ZERO:
				regex_keep ( stack, slots, op.a, 0 );
				pc++;
				break;
			case regex_op_kind::COUNT_LOOP: {
				int32_t done = slots [ op.a ];

				if ( done < op.c ) {
					pc++;
				} else if ( op.d >= 0 && done >= op.d ) {
					pc = op.b;
				} else {
					regex_frame& branch = stack.emplace ( );

					branch.pc = op.negate ? pc + 1 : op.b;
					branch.sp = sp;
					pc = op.negate ? op.b : pc + 1;
				}

				break;
			}
			case regex_op_kind::COUNT_CHECK:
				if ( slots [ op.a ] == sp && slots [ op.c ] >= op.d )
					failed = true;
				else
					pc++;

				break;
			case regex_op_kind::COUNT_NEXT:
				regex_keep ( stack, slots, op.a, slots [ op.a ] + 1 );
				pc = op.b;
				break;
			case regex_op_kind::CONDITION:
				pc = slots [ op.a * 2 ] >= 0 && slots [ op.a * 2 + 1 ] >= 0 ? pc + 1 : op.b;
				break;
			case regex_op_kind::SPLIT: {
				regex_frame& branch = stack.emplace ( );

				branch.pc = op.b;
				branch.sp = sp;
				pc = op.a;
				break;
			}
			case regex_op_kind::JUMP:
				pc = op.a;
				break;
			case regex_op_kind::BACKREF: {
				int32_t from = slots [ op.a * 2 ];
				int32_t to = slots [ op.a * 2 + 1 ];

				if ( ( from < 0 || to < 0 ) && re.python )
					failed = true;
				else if ( from < 0 || to < 0 || regex_backref ( r, from, to, sp, op.mode ) )
					pc++;
				else
					failed = true;

				break;
			}
			case regex_op_kind::LOOK:
			case regex_op_kind::ATOMIC: {
				list < int32_t > trial = slots;
				bool found = false;
				int32_t reached = sp;

				if ( op.kind == regex_op_kind::ATOMIC || !op.behind ) {
					found = regex_match_at ( r, pc + 1, sp, trial, -1 );
					reached = r.reached;
				} else if ( op.c >= 0 ) {
					int32_t start = 0;

					found = regex_step_back ( r, sp, op.c, start ) && regex_match_at ( r, pc + 1, start, trial, sp );
				} else {
					for ( int32_t start = sp; start >= 0 && !found && !r.exhausted; start-- ) {
						if ( !re.raw && start < sp && ( static_cast < uint8_t > ( r.text [ start ] ) & 0xC0 ) == 0x80 )
							continue;

						trial = slots;
						found = regex_match_at ( r, pc + 1, start, trial, sp );
					}
				}

				if ( r.exhausted )
					return false;

				if ( found != op.negate ) {
					if ( !op.negate )
						for ( int32_t i = 0; i < slots.count ( ); i++ )
							if ( trial [ i ] != slots [ i ] )
								regex_keep ( stack, slots, i, trial [ i ] );

					if ( op.kind == regex_op_kind::ATOMIC )
						sp = reached;

					pc = op.b;
				} else {
					failed = true;
				}

				break;
			}
			case regex_op_kind::LOOK_END:
				if ( target >= 0 && sp != target ) {
					failed = true;
				} else {
					r.reached = sp;

					return true;
				}

				break;
			case regex_op_kind::MATCH:
				if ( ( r.must_end >= 0 && sp != r.must_end ) || ( r.refuse_empty >= 0 && sp == r.refuse_empty ) )
					failed = true;
				else
					return true;

				break;
		}

		if ( !failed )
			continue;

		bool resumed = false;

		while ( !stack.empty ( ) && !resumed ) {
			regex_frame last = stack [ stack.count ( ) - 1 ];

			stack.pop ( );

			if ( last.slot >= 0 ) {
				slots [ last.slot ] = last.old;
				continue;
			}

			pc = last.pc;
			sp = last.sp;
			resumed = true;
		}

		if ( !resumed )
			return false;
	}
}

void base::regex_keep ( list < regex_frame >& stack, list < int32_t >& slots, int32_t slot, int32_t value ) {
	regex_frame& undo = stack.emplace ( );

	undo.pc = -1;
	undo.slot = slot;
	undo.old = slots [ slot ];
	slots [ slot ] = value;
}

bool base::regex_search ( const regex& re, const char* text, int32_t size, int32_t start, const regex_options& how, list < int32_t >& slots, int32_t& last, bool& exhausted ) {
	regex_run r;
	int32_t count = 2 * ( re.groups + 1 ) + re.registers;
	int32_t first = start < 0 ? 0 : start;

	r.re = &re;
	r.text = text ? text : "";
	r.size = size;
	r.budget = regex_step_limit;
	r.must_end = how.full ? size : -1;
	r.refuse_empty = how.must_advance ? first : -1;
	exhausted = false;
	last = -1;

	for ( int32_t at = first; at <= size; ) {
		slots.clear ( );

		for ( int32_t i = 0; i < count; i++ )
			slots.push ( -1 );

		if ( regex_match_at ( r, 0, at, slots, -1 ) ) {
			last = re.last >= 0 ? slots [ re.last ] : -1;
			slots.resize ( 2 * ( re.groups + 1 ) );

			return true;
		}

		if ( r.exhausted ) {
			exhausted = true;

			return false;
		}

		if ( how.anchored || re.sticky || at >= size )
			break;

		at++;

		while ( !re.raw && at < size && ( static_cast < uint8_t > ( r.text [ at ] ) & 0xC0 ) == 0x80 )
			at++;
	}

	return false;
}

bool base::regex_exec ( const regex& re, const char* text, int32_t size, int32_t start, list < int32_t >& slots, bool& exhausted ) {
	regex_options how;
	int32_t last = -1;

	return regex_search ( re, text, size, start, how, slots, last, exhausted );
}