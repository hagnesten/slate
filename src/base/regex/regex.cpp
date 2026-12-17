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
		for ( int32_t i = 0; i + 1 < in.ranges.count ( ) && !found; i += 2 )
			found = tries [ t ] >= in.ranges [ i ] && tries [ t ] <= in.ranges [ i + 1 ];

	return found != in.negated;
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
	int32_t register_base = 2 * ( p.groups + 1 );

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
		case regex_node_kind::NOT_WORD_EDGE: {
			regex_op& op = out.code.emplace ( );
			regex_op_kind kinds [ 7 ] = { regex_op_kind::CHAR, regex_op_kind::ANY, regex_op_kind::CLASS, regex_op_kind::BEGIN, regex_op_kind::END, regex_op_kind::WORD_EDGE, regex_op_kind::NOT_WORD_EDGE };

			op.kind = kinds [ static_cast < int32_t > ( made.kind ) - 1 ];
			op.a = made.kind == regex_node_kind::CLASS ? made.index : static_cast < int32_t > ( made.code );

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

			if ( !regex_emit ( out, p, made.kids [ 0 ], error ) )
				return false;

			out.code.emplace ( ).kind = regex_op_kind::LOOK_END;
			out.code [ at ].b = out.code.count ( );

			return true;
		}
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

	if ( r.text [ sp ] == 0 ) {
		size = 1;

		return 0;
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

	while ( start > 0 && sp - start < 4 && ( static_cast < uint8_t > ( r.text [ start ] ) & 0xC0 ) == 0x80 )
		start--;

	return regex_code_at ( r, start, size );
}

bool base::regex_backref ( const regex_run& r, int32_t from, int32_t to, int32_t& sp ) {
	int32_t at = sp;

	while ( from < to ) {
		int32_t want_size = 0;
		int32_t have_size = 0;
		uint32_t want = regex_code_at ( r, from, want_size );
		uint32_t have = regex_code_at ( r, at, have_size );

		if ( have_size == 0 || !( want == have || ( r.re->ignore_case && regex_fold ( want ) == regex_fold ( have ) ) ) )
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

				if ( size == 0 || !( code == want || ( re.ignore_case && regex_fold ( code ) == regex_fold ( want ) ) ) ) {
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

				if ( size == 0 || ( !re.dot_all && ( code == '\n' || code == '\r' || code == 0x2028 || code == 0x2029 ) ) ) {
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

				if ( size == 0 || !regex_class_has ( re.classes [ op.a ], code, re.ignore_case ) ) {
					failed = true;
				} else {
					sp += size;
					pc++;
				}

				break;
			}
			case regex_op_kind::BEGIN: {
				uint32_t before = sp > 0 ? regex_code_before ( r, sp ) : 0;

				if ( sp == 0 || ( re.multiline && ( before == '\n' || before == '\r' || before == 0x2028 || before == 0x2029 ) ) )
					pc++;
				else
					failed = true;

				break;
			}
			case regex_op_kind::END: {
				int32_t size = 0;
				uint32_t after = regex_code_at ( r, sp, size );

				if ( sp >= r.size || ( re.multiline && ( after == '\n' || after == '\r' || after == 0x2028 || after == 0x2029 ) ) )
					pc++;
				else
					failed = true;

				break;
			}
			case regex_op_kind::WORD_EDGE:
			case regex_op_kind::NOT_WORD_EDGE: {
				int32_t size = 0;
				bool before = sp > 0 && regex_is_word ( regex_code_before ( r, sp ) );
				bool after = sp < r.size && regex_is_word ( regex_code_at ( r, sp, size ) );
				bool edge = before != after;

				if ( edge == ( op.kind == regex_op_kind::WORD_EDGE ) )
					pc++;
				else
					failed = true;

				break;
			}
			case regex_op_kind::SAVE:
			case regex_op_kind::PROGRESS: {
				regex_frame& undo = stack.emplace ( );

				undo.pc = -1;
				undo.slot = op.a;
				undo.old = slots [ op.a ];
				slots [ op.a ] = sp;
				pc++;
				break;
			}
			case regex_op_kind::CHECK:
				if ( slots [ op.a ] == sp )
					failed = true;
				else
					pc++;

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

				if ( from < 0 || to < 0 || regex_backref ( r, from, to, sp ) )
					pc++;
				else
					failed = true;

				break;
			}
			case regex_op_kind::LOOK: {
				list < int32_t > trial = slots;
				bool found = false;

				if ( !op.behind ) {
					found = regex_match_at ( r, pc + 1, sp, trial, -1 );
				} else {
					for ( int32_t start = sp; start >= 0 && !found && !r.exhausted; start-- ) {
						if ( start < sp && ( static_cast < uint8_t > ( r.text [ start ] ) & 0xC0 ) == 0x80 )
							continue;

						trial = slots;
						found = regex_match_at ( r, pc + 1, start, trial, sp );
					}
				}

				if ( r.exhausted )
					return false;

				if ( found != op.negate ) {
					if ( !op.negate ) {
						for ( int32_t i = 0; i < slots.count ( ); i++ ) {
							if ( trial [ i ] == slots [ i ] )
								continue;

							regex_frame& undo = stack.emplace ( );

							undo.pc = -1;
							undo.slot = i;
							undo.old = slots [ i ];
							slots [ i ] = trial [ i ];
						}
					}

					pc = op.b;
				} else {
					failed = true;
				}

				break;
			}
			case regex_op_kind::LOOK_END:
				if ( target >= 0 && sp != target )
					failed = true;
				else
					return true;

				break;
			case regex_op_kind::MATCH:
				return true;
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

bool base::regex_exec ( const regex& re, const char* text, int32_t size, int32_t start, list < int32_t >& slots, bool& exhausted ) {
	regex_run r;
	int32_t count = 2 * ( re.groups + 1 ) + re.registers;

	r.re = &re;
	r.text = text ? text : "";
	r.size = size;
	r.budget = regex_step_limit;
	exhausted = false;

	for ( int32_t at = start < 0 ? 0 : start; at <= size; ) {
		slots.clear ( );

		for ( int32_t i = 0; i < count; i++ )
			slots.push ( -1 );

		if ( regex_match_at ( r, 0, at, slots, -1 ) ) {
			slots.resize ( 2 * ( re.groups + 1 ) );

			return true;
		}

		if ( r.exhausted ) {
			exhausted = true;

			return false;
		}

		if ( re.sticky || at >= size )
			break;

		at++;

		while ( at < size && ( static_cast < uint8_t > ( r.text [ at ] ) & 0xC0 ) == 0x80 )
			at++;
	}

	return false;
}