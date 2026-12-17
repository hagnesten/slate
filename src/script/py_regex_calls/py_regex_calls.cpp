#include "script/py_regex_calls/py_regex_calls.h"
#include "script/py_regex/py_regex.h"
#include "script/py_text/py_text.h"
#include "base/strings/strings.h"

void script::py_re_cursor_at ( py_re_cursor& at, const char* text, int32_t size, bool bytes ) {
	at.text = text;
	at.size = size;
	at.byte = 0;
	at.point = 0;
	at.plain = bytes || py_text_plain ( text, size );
}

int64_t script::py_re_point_of ( py_re_cursor& at, int32_t byte ) {
	if ( byte < 0 )
		return -1;

	if ( at.plain )
		return byte;

	while ( at.byte < byte && at.byte < at.size ) {
		at.byte += py_point_length ( at.text, at.size, at.byte );
		at.point++;
	}

	while ( at.byte > byte && at.byte > 0 ) {
		at.byte = py_point_back ( at.text, at.byte );
		at.point--;
	}

	return at.point;
}

int32_t script::py_re_byte_of ( py_re_cursor& at, int64_t point ) {
	if ( at.plain )
		return static_cast < int32_t > ( point );

	while ( at.point < point && at.byte < at.size ) {
		at.byte += py_point_length ( at.text, at.size, at.byte );
		at.point++;
	}

	while ( at.point > point && at.byte > 0 ) {
		at.byte = py_point_back ( at.text, at.byte );
		at.point--;
	}

	return at.byte;
}

bool script::py_re_whole ( const value& one, int64_t& out ) {
	if ( one.type == kind::INT ) {
		out = one.whole;

		return true;
	}

	if ( one.type == kind::BOOL ) {
		out = one.flag ? 1 : 0;

		return true;
	}

	return false;
}

bool script::py_re_open ( machine& m, const value& one, int64_t pos, int64_t endpos, py_re_subject& out ) {
	if ( one.type != kind::TEXT && one.type != kind::BYTES ) {
		base::writer text;

		text.add ( "expected string or bytes-like object, got '" ).add ( type_name_in ( one, style::PYTHON ) ).add ( "'" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	out.text = one.ref->text.get ( ) ? one.ref->text.get ( ) : "";
	out.size = one.ref->text.size;
	out.bytes = one.type == kind::BYTES;
	py_re_cursor_at ( out.cursor, out.text, out.size, out.bytes );

	int64_t points = out.cursor.plain ? out.size : py_points ( out.text, out.size );

	pos = pos < 0 ? 0 : pos > points ? points : pos;
	endpos = endpos < 0 ? 0 : endpos > points ? points : endpos;
	out.first = pos;
	out.last = endpos;
	out.start = py_re_byte_of ( out.cursor, pos );
	out.end = py_re_byte_of ( out.cursor, endpos );

	return true;
}

script::value script::py_re_failure ( machine& m, int32_t kind, const char* message, int32_t size, int64_t place ) {
	value made = make_list ( *m.memory );

	made.ref->frozen = true;
	made.ref->items.push ( make_bool ( false ) );
	made.ref->items.push ( make_int ( kind ) );
	made.ref->items.push ( make_text ( *m.memory, message, size ) );
	made.ref->items.push ( place < 0 ? make_none ( ) : make_int ( place ) );

	return made;
}

int32_t script::py_re_lookup ( machine& m, const value& pattern, int64_t flags, value& failure ) {
	if ( pattern.type != kind::TEXT && pattern.type != kind::BYTES ) {
		vm_raise ( m, "TypeError", "first argument must be string or compiled pattern" );

		return -2;
	}

	const char* text = pattern.ref->text.get ( ) ? pattern.ref->text.get ( ) : "";
	int32_t size = pattern.ref->text.size;
	bool bytes = pattern.type == kind::BYTES;

	for ( int32_t i = 0; i < m.regexes.count ( ); i++ ) {
		const regex_cache& each = m.regexes [ i ];

		if ( each.bytes == bytes && each.flags == flags && each.source.size == size && ( size == 0 || base::same ( each.source.get ( ), text, size ) ) )
			return i;
	}

	py_re_source s;
	base::regex made;
	int32_t final_flags = 0;

	if ( !py_re_compile ( text, size, bytes, static_cast < int32_t > ( flags ), s, made, final_flags ) ) {
		int32_t kind = s.problem == py_re_problem::OVERFLOW ? 2 : s.problem == py_re_problem::VALUE ? 3 : 1;

		failure = py_re_failure ( m, kind, s.message.get ( ), s.message.size ( ), s.place );

		return -1;
	}

	if ( m.regexes.count ( ) >= 256 )
		m.regexes.clear ( );

	regex_cache& kept = m.regexes.emplace ( );

	kept.source = base::text ( text, size );
	kept.bytes = bytes;
	kept.flags = flags;
	kept.final_flags = final_flags;
	kept.compiled = made;

	return m.regexes.count ( ) - 1;
}

bool script::py_re_search ( machine& m, const base::regex& re, py_re_subject& subject, int32_t from, const base::regex_options& how, base::list < int32_t >& slots, int32_t& last, bool& found ) {
	bool exhausted = false;

	found = base::regex_search ( re, subject.text, subject.end, from, how, slots, last, exhausted );

	if ( exhausted )
		return vm_raise ( m, "RuntimeError", "maximum regular expression steps exceeded" );

	return true;
}

script::value script::py_re_piece ( machine& m, const py_re_subject& subject, int32_t from, int32_t to ) {
	if ( subject.bytes )
		return make_bytes ( *m.memory, subject.text + from, to - from, true );

	return make_text ( *m.memory, subject.text + from, to - from );
}

script::value script::py_re_spans ( machine& m, py_re_subject& subject, const base::list < int32_t >& slots, int32_t last ) {
	value spans = make_list ( *m.memory );
	value made = make_list ( *m.memory );

	for ( int32_t i = 0; i < slots.count ( ); i++ )
		spans.ref->items.push ( make_int ( slots [ i ] < 0 || ( i & 1 ? slots [ i - 1 ] < 0 : slots [ i + 1 ] < 0 ) ? -1 : py_re_point_of ( subject.cursor, slots [ i ] ) ) );

	made.ref->frozen = true;
	made.ref->items.push ( spans );
	made.ref->items.push ( last >= 1 ? make_int ( last ) : make_none ( ) );

	return made;
}

bool script::py_re_template ( machine& m, const base::regex& re, const value& source, value& out ) {
	if ( source.type != kind::TEXT && source.type != kind::BYTES )
		return vm_raise ( m, "TypeError", "expected str or bytes-like object" );

	py_re_source s;
	base::writer literal;
	value parts = make_list ( *m.memory );

	s.text = source.ref->text.get ( ) ? source.ref->text.get ( ) : "";
	s.size = source.ref->text.size;
	s.bytes = source.type == kind::BYTES;

	while ( s.problem == py_re_problem::NONE && s.at < s.size ) {
		int32_t size = 0;

		if ( s.text [ s.at ] != '\\' ) {
			py_re_code ( s, s.at, size );
			literal.add ( s.text + s.at, size );
			s.at += size;
			continue;
		}

		int32_t start = s.at;

		if ( start + 1 >= s.size ) {
			py_re_bad_end ( s );
			break;
		}

		uint32_t letter = py_re_code ( s, start + 1, size );
		int64_t group = -1;
		int64_t group_place = -1;

		s.at = start + 1 + size;

		if ( letter == 'g' ) {
			int32_t from = 0;
			int32_t to = 0;

			if ( !py_re_take ( s, '<' ) ) {
				py_re_fail ( s, s.at, "missing <" );
				break;
			}

			if ( !py_re_until ( s, '>', "group name", from, to ) )
				break;

			bool numeric = true;
			int64_t number = 0;

			for ( int32_t i = from; i < to; i++ ) {
				numeric = numeric && s.text [ i ] >= '0' && s.text [ i ] <= '9';
				number = numeric && number < 1000000000000ll ? number * 10 + ( s.text [ i ] - '0' ) : number;
			}

			if ( !numeric ) {
				if ( !py_re_check_name ( s, from, to ) )
					break;

				for ( int32_t i = 1; i < re.names.count ( ) && group < 0; i++ )
					if ( re.names [ i ].size == to - from && to > from && base::same ( re.names [ i ].get ( ), s.text + from, to - from ) )
						group = i;

				if ( group < 0 ) {
					base::writer message;

					message.add ( "unknown group name " );
					py_re_quote_name ( s, from, to, message );
					out = py_re_failure ( m, 4, message.get ( ), message.size ( ), -1 );

					return true;
				}
			} else {
				group = number;

				if ( group >= py_re_most_groups ) {
					base::writer message;

					message.add ( "invalid group reference " ).number ( group );
					py_re_fail_with ( s, py_re_place ( s, from ), message );
					break;
				}
			}

			group_place = py_re_place ( s, from );
		} else if ( letter == '0' ) {
			int32_t number = 0;

			for ( int32_t i = 0; i < 2 && py_re_digit ( s, s.at, 8 ); i++ )
				number = number * 8 + ( s.text [ s.at++ ] - '0' );

			if ( s.bytes )
				literal.letter ( static_cast < char > ( number & 0xFF ) );
			else
				py_point_put ( static_cast < uint32_t > ( number & 0xFF ), literal );

			continue;
		} else if ( letter >= '1' && letter <= '9' ) {
			group = letter - '0';

			if ( py_re_digit ( s, s.at, 10 ) ) {
				char second = s.text [ s.at++ ];

				if ( letter <= '7' && second <= '7' && py_re_digit ( s, s.at, 8 ) ) {
					char third = s.text [ s.at++ ];
					int32_t number = ( static_cast < int32_t > ( letter ) - '0' ) * 64 + ( second - '0' ) * 8 + ( third - '0' );

					if ( number > 0377 ) {
						base::writer message;

						message.add ( "octal escape value " ).add ( s.text + start, s.at - start ).add ( " outside of range 0-0o377" );
						py_re_fail_with ( s, py_re_place ( s, start ), message );
						break;
					}

					if ( s.bytes )
						literal.letter ( static_cast < char > ( number ) );
					else
						py_point_put ( static_cast < uint32_t > ( number ), literal );

					continue;
				}

				group = group * 10 + ( second - '0' );
			}

			group_place = py_re_place ( s, start + 1 );
		} else {
			const char* escapes = "a\007b\010f\014n\012r\015t\011v\013\\\\";
			bool known = false;

			for ( int32_t i = 0; escapes [ i ] && !known; i += 2 ) {
				if ( static_cast < uint32_t > ( escapes [ i ] ) == letter ) {
					literal.letter ( escapes [ i + 1 ] );
					known = true;
				}
			}

			if ( known )
				continue;

			if ( letter < 0x80 && py_re_letter ( letter ) ) {
				base::writer message;

				message.add ( "bad escape " ).add ( s.text + start, s.at - start );
				py_re_fail_with ( s, py_re_place ( s, start ), message );
				break;
			}

			literal.add ( s.text + start, s.at - start );
			continue;
		}

		if ( group > re.groups ) {
			base::writer message;

			message.add ( "invalid group reference " ).number ( group );
			py_re_fail_with ( s, group_place, message );
			break;
		}

		if ( literal.size ( ) > 0 ) {
			parts.ref->items.push ( s.bytes ? make_bytes ( *m.memory, literal.get ( ), literal.size ( ), true ) : make_text ( *m.memory, literal.get ( ), literal.size ( ) ) );
			literal.clear ( );
		}

		parts.ref->items.push ( make_int ( group ) );
	}

	if ( s.problem != py_re_problem::NONE ) {
		out = py_re_failure ( m, 1, s.message.get ( ), s.message.size ( ), s.place );

		return true;
	}

	if ( literal.size ( ) > 0 )
		parts.ref->items.push ( s.bytes ? make_bytes ( *m.memory, literal.get ( ), literal.size ( ), true ) : make_text ( *m.memory, literal.get ( ), literal.size ( ) ) );

	out = make_list ( *m.memory );
	out.ref->frozen = true;
	out.ref->items.push ( make_bool ( true ) );
	out.ref->items.push ( parts );

	return true;
}

void script::py_re_expand ( const value& parts, const py_re_subject& subject, const base::list < int32_t >& slots, base::writer& out ) {
	for ( const value& part : parts.ref->items ) {
		if ( part.type == kind::INT ) {
			int64_t group = part.whole;

			if ( group * 2 + 1 < slots.count ( ) && slots [ group * 2 ] >= 0 && slots [ group * 2 + 1 ] >= 0 )
				out.add ( subject.text + slots [ group * 2 ], slots [ group * 2 + 1 ] - slots [ group * 2 ] );

			continue;
		}

		if ( part.ref && part.ref->text.size > 0 )
			out.add ( part.ref->text.get ( ), part.ref->text.size );
	}
}

script::value script::py_re_finish ( machine& m, const py_re_subject& subject, base::writer& out ) {
	int32_t size = out.size ( );
	const char* text = size > 0 ? out.get ( ) : "";

	if ( subject.bytes )
		return make_bytes ( *m.memory, text, size, true );

	return make_text ( *m.memory, text, size );
}

bool script::py_re_collect ( machine& m, const base::regex& re, py_re_subject& subject, int64_t limit, base::list < base::list < int32_t > >& found, base::list < int32_t >& lasts ) {
	int32_t at = subject.start;
	bool advance = false;

	if ( limit < 0 || subject.last < subject.first )
		return true;

	while ( limit == 0 || found.count ( ) < limit ) {
		base::regex_options how;
		base::list < int32_t > slots;
		int32_t last = -1;
		bool hit = false;

		how.must_advance = advance;

		if ( !py_re_search ( m, re, subject, at, how, slots, last, hit ) )
			return false;

		if ( !hit )
			break;

		advance = slots [ 1 ] == slots [ 0 ];
		at = slots [ 1 ];
		found.push ( slots );
		lasts.push ( last );
	}

	return true;
}

bool script::py_regex_call ( machine& m, py_args& given, value& out ) {
	int64_t operation = -1;

	if ( given.count < 3 || !py_re_whole ( given.items [ 0 ], operation ) )
		return vm_raise ( m, "TypeError", "regex call needs an operation" );

	out = make_none ( );

	if ( operation == 5 ) {
		py_re_subject subject;
		base::list < int32_t > slots;
		base::writer text;

		if ( given.count < 4 || given.items [ 1 ].type != kind::LIST || given.items [ 3 ].type != kind::LIST || !py_re_open ( m, given.items [ 2 ], 0, 0x7FFFFFFF, subject ) )
			return m.failed ? false : vm_raise ( m, "TypeError", "expand needs parts, a string and spans" );

		for ( const value& each : given.items [ 3 ].ref->items )
			slots.push ( each.type == kind::INT && each.whole >= 0 ? py_re_byte_of ( subject.cursor, each.whole ) : -1 );

		py_re_expand ( given.items [ 1 ], subject, slots, text );
		out = py_re_finish ( m, subject, text );

		return true;
	}

	int64_t flags = 0;
	value failure;

	if ( !py_re_whole ( given.items [ 2 ], flags ) )
		return vm_raise ( m, "TypeError", "flags must be an integer" );

	int32_t index = py_re_lookup ( m, given.items [ 1 ], flags, failure );

	if ( index == -2 )
		return false;

	if ( index < 0 ) {
		out = failure;

		return true;
	}

	const base::regex& re = m.regexes [ index ].compiled;

	if ( operation == 0 ) {
		value names = make_list ( *m.memory );

		for ( int32_t i = 1; i < re.names.count ( ); i++ ) {
			if ( re.names [ i ].size == 0 )
				continue;

			value pair = make_list ( *m.memory );

			pair.ref->frozen = true;
			pair.ref->items.push ( make_text ( *m.memory, re.names [ i ].get ( ), re.names [ i ].size ) );
			pair.ref->items.push ( make_int ( i ) );
			names.ref->items.push ( pair );
		}

		out = make_list ( *m.memory );
		out.ref->frozen = true;
		out.ref->items.push ( make_bool ( true ) );
		out.ref->items.push ( make_int ( re.groups ) );
		out.ref->items.push ( names );
		out.ref->items.push ( make_int ( m.regexes [ index ].final_flags ) );

		return true;
	}

	if ( operation == 4 )
		return given.count >= 4 && py_re_template ( m, re, given.items [ 3 ], out );

	py_re_subject subject;
	int32_t subject_at = operation == 6 ? 4 : 3;
	int64_t pos = 0;
	int64_t endpos = 0x7FFFFFFF;

	if ( given.count <= subject_at )
		return vm_raise ( m, "TypeError", "regex call is missing its string" );

	if ( ( operation == 1 || operation == 2 || operation == 3 ) && given.count >= 6 && ( !py_re_whole ( given.items [ 4 ], pos ) || !py_re_whole ( given.items [ 5 ], endpos ) ) )
		return vm_raise ( m, "TypeError", "positions must be integers" );

	if ( !py_re_open ( m, given.items [ subject_at ], pos, endpos, subject ) )
		return false;

	if ( operation == 1 ) {
		int64_t mode = 0;
		base::regex_options how;
		base::list < int32_t > slots;
		int32_t last = -1;
		bool found = false;

		if ( given.count >= 7 )
			py_re_whole ( given.items [ 6 ], mode );

		how.anchored = mode >= 1;
		how.full = mode == 2;

		if ( subject.last < subject.first )
			return true;

		if ( !py_re_search ( m, re, subject, subject.start, how, slots, last, found ) )
			return false;

		if ( found )
			out = py_re_spans ( m, subject, slots, last );

		return true;
	}

	int64_t limit = 0;

	if ( operation == 2 && given.count >= 7 )
		py_re_whole ( given.items [ 6 ], limit );

	if ( operation == 6 && given.count >= 6 )
		py_re_whole ( given.items [ 5 ], limit );

	if ( operation == 7 && given.count >= 5 )
		py_re_whole ( given.items [ 4 ], limit );

	base::list < base::list < int32_t > > found;
	base::list < int32_t > lasts;

	if ( !py_re_collect ( m, re, subject, limit, found, lasts ) )
		return false;

	out = make_list ( *m.memory );

	if ( operation == 2 ) {
		for ( int32_t i = 0; i < found.count ( ); i++ )
			out.ref->items.push ( py_re_spans ( m, subject, found [ i ], lasts [ i ] ) );

		return true;
	}

	if ( operation == 3 ) {
		for ( const base::list < int32_t >& slots : found ) {
			if ( re.groups == 0 ) {
				out.ref->items.push ( py_re_piece ( m, subject, slots [ 0 ], slots [ 1 ] ) );
				continue;
			}

			value row = make_list ( *m.memory );

			row.ref->frozen = true;

			for ( int32_t g = 1; g <= re.groups; g++ )
				row.ref->items.push ( slots [ g * 2 ] >= 0 && slots [ g * 2 + 1 ] >= 0 ? py_re_piece ( m, subject, slots [ g * 2 ], slots [ g * 2 + 1 ] ) : py_re_piece ( m, subject, 0, 0 ) );

			out.ref->items.push ( re.groups == 1 ? row.ref->items [ 0 ] : row );
		}

		return true;
	}

	if ( operation == 6 ) {
		base::writer text;
		int32_t last = 0;

		if ( given.items [ 3 ].type != kind::LIST )
			return vm_raise ( m, "TypeError", "sub needs template parts" );

		for ( const base::list < int32_t >& slots : found ) {
			text.add ( subject.text + last, slots [ 0 ] - last );
			py_re_expand ( given.items [ 3 ], subject, slots, text );
			last = slots [ 1 ];
		}

		text.add ( subject.text + last, subject.size - last );
		out = make_list ( *m.memory );
		out.ref->frozen = true;
		out.ref->items.push ( py_re_finish ( m, subject, text ) );
		out.ref->items.push ( make_int ( found.count ( ) ) );

		return true;
	}

	if ( operation == 7 ) {
		int32_t last = 0;

		for ( const base::list < int32_t >& slots : found ) {
			out.ref->items.push ( py_re_piece ( m, subject, last, slots [ 0 ] ) );

			for ( int32_t g = 1; g <= re.groups; g++ )
				out.ref->items.push ( slots [ g * 2 ] >= 0 && slots [ g * 2 + 1 ] >= 0 ? py_re_piece ( m, subject, slots [ g * 2 ], slots [ g * 2 + 1 ] ) : make_none ( ) );

			last = slots [ 1 ];
		}

		out.ref->items.push ( py_re_piece ( m, subject, last, subject.size ) );

		return true;
	}

	return vm_raise ( m, "ValueError", "unknown regex operation" );
}