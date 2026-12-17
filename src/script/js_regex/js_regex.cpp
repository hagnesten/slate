#include "script/js_regex/js_regex.h"
#include "script/js_units/js_units.h"
#include "base/strings/strings.h"

bool script::js_is_regexp ( const value& one ) {
	return one.type == kind::MAP && one.ref && one.ref->role == js_role_regexp;
}

const char* script::js_regexp_source ( const value& re ) {
	return re.ref->text.get ( ) ? re.ref->text.get ( ) : "";
}

const char* script::js_regexp_flags ( const value& re ) {
	return re.ref->held.type == kind::TEXT && re.ref->held.ref->text.get ( ) ? re.ref->held.ref->text.get ( ) : "";
}

bool script::js_regexp_make ( machine& m, const value& pattern, const value& flags, value& out ) {
	base::writer source;
	base::writer marks;

	if ( js_is_regexp ( pattern ) ) {
		source.add ( js_regexp_source ( pattern ) );

		if ( flags.type == kind::UNDEFINED )
			marks.add ( js_regexp_flags ( pattern ) );
	} else if ( pattern.type != kind::UNDEFINED ) {
		js_string ( m, pattern, source );
	}

	if ( flags.type != kind::UNDEFINED )
		js_string ( m, flags, marks );

	if ( source.size ( ) == 0 )
		source.add ( "(?:)" );

	base::regex checked;
	base::writer problem;

	if ( !base::regex_compile ( source.get ( ), marks.size ( ) ? marks.get ( ) : "", checked, problem ) ) {
		base::writer text;

		if ( base::starts ( problem.get ( ), "Invalid flags" ) )
			text.add ( problem.get ( ) );
		else
			text.add ( "Invalid regular expression: /" ).add ( source.get ( ) ).add ( "/" ).add ( marks.size ( ) ? marks.get ( ) : "" ).add ( ": " ).add ( problem.get ( ) );

		return vm_raise ( m, "SyntaxError", text.get ( ) );
	}

	base::writer ordered;
	const char* order = "dgimsuy";

	for ( int32_t i = 0; order [ i ]; i++ )
		if ( marks.size ( ) && base::find ( marks.get ( ), base::text ( order + i, 1 ).get ( ) ) >= 0 )
			ordered.letter ( order [ i ] );

	out = make_map ( *m.memory );
	out.ref->role = js_role_regexp;
	out.ref->text = base::text ( source.get ( ), source.size ( ) );
	out.ref->held = make_text ( *m.memory, ordered.size ( ) ? ordered.get ( ) : "" );
	map_put ( *m.memory, *out.ref, "lastIndex", make_int ( 0 ) );

	return true;
}

bool script::js_regexp_compile ( machine& m, const value& re, base::regex& out ) {
	base::writer problem;

	if ( base::regex_compile ( js_regexp_source ( re ), js_regexp_flags ( re ), out, problem ) )
		return true;

	return vm_raise ( m, "SyntaxError", problem.get ( ) );
}

void script::js_regexp_write ( const value& re, base::writer& out ) {
	out.letter ( '/' ).add ( js_regexp_source ( re ) ).letter ( '/' ).add ( js_regexp_flags ( re ) );
}

bool script::js_regexp_property ( machine& m, const value& re, const char* name, value& out ) {
	const char* flags = js_regexp_flags ( re );
	const char* names [ 7 ] = { "global", "ignoreCase", "multiline", "dotAll", "unicode", "sticky", "hasIndices" };
	const char letters [ 7 ] = { 'g', 'i', 'm', 's', 'u', 'y', 'd' };

	if ( base::equal ( name, "source" ) ) {
		out = make_text ( *m.memory, js_regexp_source ( re ) );

		return true;
	}

	if ( base::equal ( name, "flags" ) ) {
		out = re.ref->held;

		return true;
	}

	for ( int32_t i = 0; i < 7; i++ ) {
		if ( !base::equal ( name, names [ i ] ) )
			continue;

		bool on = false;

		for ( int32_t k = 0; flags [ k ]; k++ )
			on = on || flags [ k ] == letters [ i ];

		out = make_bool ( on );

		return true;
	}

	return false;
}

int64_t script::js_regexp_last ( machine& m, const value& re, const char* text, int32_t size ) {
	int32_t at = map_find_text ( *re.ref, "lastIndex" );

	if ( at < 0 )
		return 0;

	double place = js_number ( re.ref->items [ at ] );
	int64_t unit = place != place || place < 0.0 ? 0 : place > 2147483647.0 ? 2147483647 : static_cast < int64_t > ( place );

	if ( unit > js_units_in ( text, size ) )
		return static_cast < int64_t > ( size ) + 1;

	return js_unit_byte ( text, size, unit );
}

void script::js_regexp_set_last ( machine& m, const value& re, int64_t place, const char* text, int32_t size ) {
	map_put ( *m.memory, *re.ref, "lastIndex", make_int ( place <= 0 ? 0 : js_byte_unit ( text, size, static_cast < int32_t > ( place ) ) ) );
}

int32_t script::js_regexp_next ( const char* text, int32_t size, int32_t at ) {
	at++;

	while ( at < size && ( static_cast < uint8_t > ( text [ at ] ) & 0xC0 ) == 0x80 )
		at++;

	return at;
}

bool script::js_regexp_search ( machine& m, const base::regex& re, const char* text, int32_t size, int32_t start, base::list < int32_t >& slots, bool& found ) {
	bool exhausted = false;

	found = start <= size && base::regex_exec ( re, text, size, start, slots, exhausted );

	if ( exhausted )
		return vm_raise ( m, "RangeError", "Maximum regular expression work exceeded" );

	return true;
}

script::value script::js_match_array ( machine& m, const base::regex& re, const value& input, const base::list < int32_t >& slots ) {
	value made = make_list ( *m.memory );
	value extra = make_map ( *m.memory );
	const char* text = input.ref->text.get ( ) ? input.ref->text.get ( ) : "";
	bool named = false;

	for ( int32_t i = 0; i <= re.groups; i++ ) {
		int32_t from = slots [ i * 2 ];
		int32_t to = slots [ i * 2 + 1 ];

		made.ref->items.push ( from >= 0 && to >= from ? make_text ( *m.memory, text + from, to - from ) : make_undefined ( ) );
		named = named || ( i > 0 && !re.names [ i ].empty ( ) );
	}

	map_put ( *m.memory, *extra.ref, "index", make_int ( js_byte_unit ( text, input.ref->text.size, slots [ 0 ] ) ) );
	map_put ( *m.memory, *extra.ref, "input", input );

	if ( named ) {
		value groups = make_map ( *m.memory );

		for ( int32_t i = 1; i <= re.groups; i++ )
			if ( !re.names [ i ].empty ( ) )
				map_put ( *m.memory, *groups.ref, re.names [ i ].get ( ), made.ref->items [ i ] );

		map_put ( *m.memory, *extra.ref, "groups", groups );
	} else {
		map_put ( *m.memory, *extra.ref, "groups", make_undefined ( ) );
	}

	made.ref->held = extra;

	return made;
}

bool script::js_regexp_exec ( machine& m, const value& re, const value& subject, value& out ) {
	base::regex compiled;
	base::list < int32_t > slots;
	bool found = false;

	if ( !js_regexp_compile ( m, re, compiled ) )
		return false;

	value input = js_text ( m, subject );
	const char* text = input.ref->text.get ( ) ? input.ref->text.get ( ) : "";
	int32_t size = input.ref->text.size;
	bool moving = compiled.global || compiled.sticky;
	int64_t start = moving ? js_regexp_last ( m, re, text, size ) : 0;

	out = make_none ( );

	if ( start > size ) {
		js_regexp_set_last ( m, re, 0, text, size );

		return true;
	}

	if ( !js_regexp_search ( m, compiled, text, size, static_cast < int32_t > ( start ), slots, found ) )
		return false;

	if ( !found ) {
		if ( moving )
			js_regexp_set_last ( m, re, 0, text, size );

		return true;
	}

	if ( moving )
		js_regexp_set_last ( m, re, slots [ 1 ], text, size );

	out = js_match_array ( m, compiled, input, slots );

	return true;
}

void script::js_replacement ( machine& m, const char* swap, int32_t swap_size, const base::regex& re, const char* text, int32_t size, const base::list < int32_t >& slots, base::writer& out ) {
	bool named = false;

	for ( int32_t i = 1; i <= re.groups; i++ )
		named = named || !re.names [ i ].empty ( );

	for ( int32_t i = 0; i < swap_size; i++ ) {
		char one = swap [ i ];
		char next = i + 1 < swap_size ? swap [ i + 1 ] : 0;

		if ( one != '$' || !next ) {
			out.letter ( one );
			continue;
		}

		if ( next == '$' ) {
			out.letter ( '$' );
			i++;
		} else if ( next == '&' ) {
			out.add ( text + slots [ 0 ], slots [ 1 ] - slots [ 0 ] );
			i++;
		} else if ( next == '`' ) {
			out.add ( text, slots [ 0 ] );
			i++;
		} else if ( next == '\'' ) {
			out.add ( text + slots [ 1 ], size - slots [ 1 ] );
			i++;
		} else if ( next >= '0' && next <= '9' ) {
			int32_t number = next - '0';
			int32_t used = 1;
			char third = i + 2 < swap_size ? swap [ i + 2 ] : 0;

			if ( third >= '0' && third <= '9' && number * 10 + ( third - '0' ) >= 1 && number * 10 + ( third - '0' ) <= re.groups ) {
				number = number * 10 + ( third - '0' );
				used = 2;
			}

			if ( number < 1 || number > re.groups ) {
				out.letter ( '$' );
				continue;
			}

			if ( slots [ number * 2 ] >= 0 && slots [ number * 2 + 1 ] >= 0 )
				out.add ( text + slots [ number * 2 ], slots [ number * 2 + 1 ] - slots [ number * 2 ] );

			i += used;
		} else if ( next == '<' && named ) {
			int32_t close = i + 2;

			while ( close < swap_size && swap [ close ] != '>' )
				close++;

			if ( close >= swap_size ) {
				out.letter ( '$' );
				continue;
			}

			for ( int32_t g = 1; g <= re.groups; g++ )
				if ( re.names [ g ].size == close - i - 2 && base::same ( re.names [ g ].get ( ), swap + i + 2, close - i - 2 ) && slots [ g * 2 ] >= 0 && slots [ g * 2 + 1 ] >= 0 )
					out.add ( text + slots [ g * 2 ], slots [ g * 2 + 1 ] - slots [ g * 2 ] );

			i = close;
		} else {
			out.letter ( '$' );
		}
	}
}

bool script::js_replace_one ( machine& m, const base::regex& re, const value& subject, const base::list < int32_t >& slots, const value& swap, base::writer& out ) {
	const char* text = subject.ref->text.get ( ) ? subject.ref->text.get ( ) : "";
	int32_t size = subject.ref->text.size;

	if ( swap.type == kind::FUNCTION || swap.type == kind::NATIVE ) {
		value matched = js_match_array ( m, re, subject, slots );
		base::list < value > given;
		value result;

		for ( const value& each : matched.ref->items )
			given.push ( each );

		given.push ( make_int ( js_byte_unit ( text, size, slots [ 0 ] ) ) );
		given.push ( subject );

		int32_t at = map_find_text ( *matched.ref->held.ref, "groups" );

		if ( at >= 0 && matched.ref->held.ref->items [ at ].type == kind::MAP )
			given.push ( matched.ref->held.ref->items [ at ] );

		if ( !js_callback ( m, swap, given.data ( ), given.count ( ), result ) )
			return false;

		value shown = js_text ( m, result );

		out.add ( shown.ref->text.get ( ) ? shown.ref->text.get ( ) : "", shown.ref->text.size );

		return true;
	}

	value pattern = js_text ( m, swap );

	js_replacement ( m, pattern.ref->text.get ( ) ? pattern.ref->text.get ( ) : "", pattern.ref->text.size, re, text, size, slots, out );

	return true;
}

bool script::js_regexp_replace ( machine& m, const value& re, const value& subject, const value& swap, bool all, value& out ) {
	base::regex compiled;
	base::list < int32_t > slots;
	base::writer made;

	if ( !js_regexp_compile ( m, re, compiled ) )
		return false;

	if ( all && !compiled.global )
		return vm_raise ( m, "TypeError", "replaceAll must be called with a global RegExp" );

	value input = js_text ( m, subject );
	const char* text = input.ref->text.get ( ) ? input.ref->text.get ( ) : "";
	int32_t size = input.ref->text.size;
	int32_t at = compiled.sticky && !compiled.global ? static_cast < int32_t > ( js_regexp_last ( m, re, text, size ) ) : 0;
	int32_t kept = 0;

	while ( at <= size ) {
		bool found = false;

		if ( !js_regexp_search ( m, compiled, text, size, at, slots, found ) )
			return false;

		if ( !found )
			break;

		made.add ( text + kept, slots [ 0 ] - kept );

		if ( !js_replace_one ( m, compiled, input, slots, swap, made ) )
			return false;

		kept = slots [ 1 ];

		if ( !compiled.global )
			break;

		at = slots [ 1 ] == slots [ 0 ] ? js_regexp_next ( text, size, slots [ 1 ] ) : slots [ 1 ];
	}

	made.add ( text + kept, size - kept );

	if ( compiled.global )
		js_regexp_set_last ( m, re, 0, text, size );

	out = make_text ( *m.memory, made.size ( ) ? made.get ( ) : "", made.size ( ) );

	return true;
}

bool script::js_regexp_split ( machine& m, const value& re, const value& subject, const value& limit, value& out ) {
	base::regex compiled;
	base::list < int32_t > slots;

	if ( !js_regexp_compile ( m, re, compiled ) )
		return false;

	compiled.sticky = true;
	out = make_list ( *m.memory );

	value input = js_text ( m, subject );
	const char* text = input.ref->text.get ( ) ? input.ref->text.get ( ) : "";
	int32_t size = input.ref->text.size;
	double wanted = limit.type == kind::UNDEFINED ? 4294967295.0 : js_number ( limit );
	int64_t most = wanted != wanted || wanted < 0.0 ? 0 : wanted > 4294967295.0 ? 4294967295ll : static_cast < int64_t > ( wanted );

	if ( most == 0 )
		return true;

	if ( size == 0 ) {
		bool found = false;

		if ( !js_regexp_search ( m, compiled, text, size, 0, slots, found ) )
			return false;

		if ( !found )
			out.ref->items.push ( input );

		return true;
	}

	int32_t start = 0;
	int32_t at = 0;

	while ( at < size ) {
		bool found = false;

		if ( !js_regexp_search ( m, compiled, text, size, at, slots, found ) )
			return false;

		if ( !found || slots [ 1 ] == start || slots [ 1 ] > size ) {
			at = js_regexp_next ( text, size, at );
			continue;
		}

		out.ref->items.push ( make_text ( *m.memory, text + start, at - start ) );

		if ( out.ref->items.count ( ) >= most )
			return true;

		for ( int32_t i = 1; i <= compiled.groups; i++ ) {
			int32_t from = slots [ i * 2 ];
			int32_t to = slots [ i * 2 + 1 ];

			out.ref->items.push ( from >= 0 && to >= from ? make_text ( *m.memory, text + from, to - from ) : make_undefined ( ) );

			if ( out.ref->items.count ( ) >= most )
				return true;
		}

		start = slots [ 1 ];
		at = start;
	}

	out.ref->items.push ( make_text ( *m.memory, text + start, size - start ) );

	return true;
}

bool script::js_regexp_call ( machine& m, js which, value* args, int32_t count, value& out ) {
	value first = count > 0 ? args [ 0 ] : make_undefined ( );
	value second = count > 1 ? args [ 1 ] : make_undefined ( );
	value third = count > 2 ? args [ 2 ] : make_undefined ( );

	switch ( which ) {
		case js::REGEXP:
			return js_regexp_make ( m, first, second, out );
		case js::REGEXP_TEST:
		case js::REGEXP_EXEC: {
			if ( !js_is_regexp ( first ) )
				return vm_raise ( m, "TypeError", "RegExp method called on an object that is not a RegExp" );

			if ( !js_regexp_exec ( m, first, second.type == kind::UNDEFINED ? make_text ( *m.memory, "undefined" ) : second, out ) )
				return false;

			if ( which == js::REGEXP_TEST )
				out = make_bool ( out.type != kind::NONE );

			return true;
		}
		case js::TEXT_REPLACE:
		case js::TEXT_REPLACE_ALL:
			return js_regexp_replace ( m, second, first, third, which == js::TEXT_REPLACE_ALL, out );
		case js::TEXT_SPLIT:
			return js_regexp_split ( m, second, first, third, out );
		case js::TEXT_MATCH:
		case js::TEXT_MATCH_ALL:
		case js::TEXT_SEARCH: {
			value re = second;

			if ( !js_is_regexp ( re ) && !js_regexp_make ( m, second.type == kind::UNDEFINED ? make_text ( *m.memory, "" ) : second, which == js::TEXT_MATCH_ALL ? make_text ( *m.memory, "g" ) : make_undefined ( ), re ) )
				return false;

			base::regex compiled;
			base::list < int32_t > slots;

			if ( !js_regexp_compile ( m, re, compiled ) )
				return false;

			const char* text = first.ref->text.get ( ) ? first.ref->text.get ( ) : "";
			int32_t size = first.ref->text.size;

			if ( which == js::TEXT_SEARCH ) {
				bool found = false;

				compiled.sticky = false;

				if ( !js_regexp_search ( m, compiled, text, size, 0, slots, found ) )
					return false;

				out = make_int ( found ? js_byte_unit ( text, size, slots [ 0 ] ) : -1 );

				return true;
			}

			if ( which == js::TEXT_MATCH && !compiled.global )
				return js_regexp_exec ( m, re, first, out );

			if ( which == js::TEXT_MATCH_ALL && !compiled.global )
				return vm_raise ( m, "TypeError", "String.prototype.matchAll called with a non-global RegExp argument" );

			value made = make_list ( *m.memory );
			int32_t at = which == js::TEXT_MATCH_ALL ? static_cast < int32_t > ( js_regexp_last ( m, re, text, size ) ) : 0;

			while ( at <= size ) {
				bool found = false;

				if ( !js_regexp_search ( m, compiled, text, size, at, slots, found ) )
					return false;

				if ( !found )
					break;

				if ( which == js::TEXT_MATCH )
					made.ref->items.push ( make_text ( *m.memory, text + slots [ 0 ], slots [ 1 ] - slots [ 0 ] ) );
				else
					made.ref->items.push ( js_match_array ( m, compiled, first, slots ) );

				at = slots [ 1 ] == slots [ 0 ] ? js_regexp_next ( text, size, slots [ 1 ] ) : slots [ 1 ];
			}

			if ( which == js::TEXT_MATCH )
				js_regexp_set_last ( m, re, 0, text, size );

			out = which == js::TEXT_MATCH && made.ref->items.empty ( ) ? make_none ( ) : made;

			return true;
		}
		default:
			return vm_fail ( m, "unknown regular expression call" );
	}
}