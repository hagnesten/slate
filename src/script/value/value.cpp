#include "script/value/value.h"
#include "script/py_text/py_text.h"
#include "base/memory/memory.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

script::value script::make_none ( ) {
	return value ( );
}

script::value script::make_undefined ( ) {
	value made;

	made.type = kind::UNDEFINED;

	return made;
}

bool script::nullish ( const value& one ) {
	return one.type == kind::NONE || one.type == kind::UNDEFINED;
}

script::value script::make_bool ( bool flag ) {
	value made;

	made.type = kind::BOOL;
	made.flag = flag;

	return made;
}

script::value script::make_int ( int64_t whole ) {
	value made;

	made.type = kind::INT;
	made.whole = whole;

	return made;
}

script::value script::make_real ( double real ) {
	value made;

	made.type = kind::REAL;
	made.real = real;

	return made;
}

script::value script::make_big ( heap& from, bool negative, const limbs& digits ) {
	limbs trimmed = digits;
	int64_t small = 0;

	big_trim ( trimmed );

	if ( big_fits_whole ( negative, trimmed, small ) )
		return make_int ( small );

	value made;

	made.type = kind::BIG;
	made.flag = negative;
	made.ref = heap_new ( from, kind::BIG );
	made.ref->digits = trimmed;
	from.bytes += static_cast < int64_t > ( trimmed.count ( ) ) * 4;

	return made;
}

bool script::whole_parts ( const value& one, bool& negative, limbs& out ) {
	if ( one.type == kind::BIG ) {
		negative = one.flag;
		out = one.ref->digits;

		return true;
	}

	if ( one.type == kind::INT || one.type == kind::BOOL ) {
		big_from_whole ( one.type == kind::BOOL ? ( one.flag ? 1 : 0 ) : one.whole, negative, out );

		return true;
	}

	return false;
}

script::object* script::heap_new ( heap& from, kind type ) {
	object* made = static_cast < object* > ( base::allocate ( sizeof ( object ) ) );

	new ( made ) object ( );
	made->type = type;
	from.all.push ( made );
	from.bytes += static_cast < int64_t > ( sizeof ( object ) );

	return made;
}

void script::heap_clear ( heap& from ) {
	for ( object* each : from.all ) {
		each->~object ( );
		base::release ( each );
	}

	from.all.clear ( );
	from.bytes = 0;
}

script::value script::make_text ( heap& from, const char* text ) {
	return make_text ( from, text, static_cast < int32_t > ( base::length ( text ) ) );
}

script::value script::make_text ( heap& from, const char* text, int32_t size ) {
	value made;

	made.type = kind::TEXT;
	made.ref = heap_new ( from, kind::TEXT );
	made.ref->text = base::text ( text, size );
	from.bytes += size;

	return made;
}

script::value script::make_bytes ( heap& from, const char* data, int32_t size, bool frozen ) {
	value made;

	made.type = kind::BYTES;
	made.ref = heap_new ( from, kind::BYTES );
	made.ref->text = base::text ( data, size );
	made.ref->frozen = frozen;
	from.bytes += size;

	return made;
}

void script::write_bytes ( const value& one, base::writer& out ) {
	const char* data = one.ref->text.chars;
	int32_t size = one.ref->text.size;
	bool single = false;
	bool twice = false;

	for ( int32_t i = 0; i < size; i++ ) {
		single = single || data [ i ] == '\'';
		twice = twice || data [ i ] == '"';
	}

	char quote = single && !twice ? '"' : '\'';

	if ( !one.ref->frozen )
		out.add ( "bytearray(" );

	out.letter ( 'b' ).letter ( quote );

	for ( int32_t i = 0; i < size; i++ ) {
		uint8_t byte = static_cast < uint8_t > ( data [ i ] );

		if ( byte == static_cast < uint8_t > ( quote ) || byte == '\\' )
			out.letter ( '\\' ).letter ( static_cast < char > ( byte ) );
		else if ( byte == '\t' )
			out.add ( "\\t" );
		else if ( byte == '\n' )
			out.add ( "\\n" );
		else if ( byte == '\r' )
			out.add ( "\\r" );
		else if ( byte < 0x20 || byte >= 0x7f )
			out.add ( "\\x" ).hex ( byte, 2 );
		else
			out.letter ( static_cast < char > ( byte ) );
	}

	out.letter ( quote );

	if ( !one.ref->frozen )
		out.letter ( ')' );
}

script::value script::make_list ( heap& from ) {
	value made;

	made.type = kind::LIST;
	made.ref = heap_new ( from, kind::LIST );

	return made;
}

script::value script::make_map ( heap& from ) {
	value made;

	made.type = kind::MAP;
	made.ref = heap_new ( from, kind::MAP );

	return made;
}

bool script::truthy ( const value& one ) {
	switch ( one.type ) {
		case kind::NONE:
		case kind::UNDEFINED:
			return false;
		case kind::BOOL:
			return one.flag;
		case kind::INT:
			return one.whole != 0;
		case kind::REAL:
			return one.real != 0.0 && one.real == one.real;
		case kind::TEXT:
		case kind::BYTES:
			return one.ref->text.size > 0;
		case kind::LIST:
			return one.ref->items.count ( ) > 0;
		case kind::MAP:
			return one.ref->keys.count ( ) > 0;
		default:
			return true;
	}
}

bool script::value_is_set ( const value& one ) {
	return one.type == kind::MAP && one.ref && one.ref->role == value_role_set;
}

void script::write_set_open ( const value& one, base::writer& out ) {
	if ( one.ref->frozen )
		out.add ( "frozenset(" );

	out.add ( one.ref->keys.empty ( ) ? ( one.ref->frozen ? "" : "set(" ) : "{" );
}

void script::write_set_close ( const value& one, base::writer& out ) {
	out.add ( one.ref->keys.empty ( ) ? ")" : one.ref->frozen ? "})" : "}" );
}

bool script::numeric ( const value& one ) {
	return one.type == kind::INT || one.type == kind::REAL || one.type == kind::BOOL;
}

double script::as_real ( const value& one ) {
	if ( one.type == kind::INT )
		return static_cast < double > ( one.whole );

	if ( one.type == kind::BOOL )
		return one.flag ? 1.0 : 0.0;

	return one.real;
}

bool script::same ( const value& a, const value& b ) {
	if ( numeric ( a ) && numeric ( b ) ) {
		if ( a.type == kind::INT && b.type == kind::INT )
			return a.whole == b.whole;

		if ( a.type == kind::INT && b.type == kind::REAL && ( a.whole > 9007199254740992ll || a.whole < -9007199254740992ll ) )
			return b.real >= -9223372036854775808.0 && b.real < 9223372036854775808.0 && static_cast < double > ( static_cast < int64_t > ( b.real ) ) == b.real && static_cast < int64_t > ( b.real ) == a.whole;

		if ( b.type == kind::INT && a.type == kind::REAL && ( b.whole > 9007199254740992ll || b.whole < -9007199254740992ll ) )
			return a.real >= -9223372036854775808.0 && a.real < 9223372036854775808.0 && static_cast < double > ( static_cast < int64_t > ( a.real ) ) == a.real && static_cast < int64_t > ( a.real ) == b.whole;

		return as_real ( a ) == as_real ( b );
	}

	if ( ( a.type == kind::BIG && b.type == kind::REAL ) || ( a.type == kind::REAL && b.type == kind::BIG ) ) {
		const value& whole = a.type == kind::BIG ? a : b;
		double real = a.type == kind::BIG ? b.real : a.real;
		bool negative = false;
		limbs truncated;

		if ( !base::big_from_real ( real, negative, truncated ) || base::big_to_real ( negative, truncated ) != real )
			return false;

		return negative == whole.flag && base::big_compare ( truncated, whole.ref->digits ) == 0;
	}

	if ( a.type != b.type )
		return false;

	if ( a.type == kind::BIG )
		return a.flag == b.flag && big_compare ( a.ref->digits, b.ref->digits ) == 0;

	if ( a.type == kind::NONE )
		return true;

	if ( a.type == kind::TEXT || a.type == kind::BYTES )
		return a.ref->text.size == b.ref->text.size && base::same ( a.ref->text.get ( ), b.ref->text.get ( ), a.ref->text.size );

	if ( a.type == kind::LIST ) {
		if ( a.ref->items.count ( ) != b.ref->items.count ( ) || a.ref->frozen != b.ref->frozen )
			return false;

		for ( int32_t i = 0; i < a.ref->items.count ( ); i++ )
			if ( !same ( a.ref->items [ i ], b.ref->items [ i ] ) )
				return false;

		return true;
	}

	if ( a.type == kind::MAP ) {
		if ( a.ref->keys.count ( ) != b.ref->keys.count ( ) || value_is_set ( a ) != value_is_set ( b ) )
			return false;

		for ( int32_t i = 0; i < a.ref->keys.count ( ); i++ ) {
			int32_t at = map_find ( *b.ref, a.ref->keys [ i ] );

			if ( at < 0 || !same ( a.ref->items [ i ], b.ref->items [ at ] ) )
				return false;
		}

		return true;
	}

	return a.ref == b.ref || same_native ( a, b );
}

bool script::same_native ( const value& a, const value& b ) {
	if ( a.type != kind::NATIVE || b.type != kind::NATIVE || !a.ref || !b.ref || a.ref->bound || b.ref->bound || a.ref->native != b.ref->native )
		return false;

	return base::equal ( a.ref->text.get ( ) ? a.ref->text.get ( ) : "", b.ref->text.get ( ) ? b.ref->text.get ( ) : "" );
}

void script::write_address ( const object* at, base::writer& out ) {
	uint64_t place = reinterpret_cast < uint64_t > ( at );
	int32_t digits = 1;

	while ( digits < 16 && ( place >> ( digits * 4 ) ) != 0 )
		digits++;

	out.add ( "0x" ).hex ( place, digits );
}

const char* script::type_name ( const value& one ) {
	return type_name_in ( one, style::SSC );
}

const char* script::type_name_in ( const value& one, style how ) {
	const char* names [ 18 ] = { "null", "bool", "int", "float", "text", "list", "map", "function", "function", "cell", "error", "undefined", "accessor", "class", "object", "generator", "int", "bytes" };
	const char* python [ 18 ] = { "NoneType", "bool", "int", "float", "str", "list", "dict", "function", "builtin_function_or_method", "cell", "Exception", "NoneType", "property", "type", "object", "generator", "int", "bytes" };
	const char* script_names [ 18 ] = { "object", "boolean", "number", "number", "string", "object", "object", "function", "function", "object", "object", "undefined", "object", "function", "object", "object", "bigint", "object" };

	if ( how == style::PYTHON && one.type == kind::BYTES && !one.ref->frozen )
		return "bytearray";

	if ( how == style::PYTHON && one.type == kind::NATIVE && one.ref->role == value_role_constant )
		return one.ref->text.is ( "Ellipsis" ) ? "ellipsis" : "NotImplementedType";

	if ( how == style::PYTHON && one.type == kind::ERROR )
		return one.ref->held.ref->text.get ( );

	if ( how != style::JAVASCRIPT && one.type == kind::INSTANCE && one.ref->held.ref )
		return one.ref->held.ref->text.get ( );

	if ( how == style::PYTHON && one.type == kind::LIST && one.ref->frozen )
		return "tuple";

	if ( how == style::PYTHON && value_is_set ( one ) )
		return one.ref->frozen ? "frozenset" : "set";

	if ( how == style::JAVASCRIPT )
		return script_names [ static_cast < int32_t > ( one.type ) ];

	return how == style::PYTHON ? python [ static_cast < int32_t > ( one.type ) ] : names [ static_cast < int32_t > ( one.type ) ];
}

script::value script::make_error ( heap& from, const char* type, const char* message ) {
	value made;

	made.type = kind::ERROR;
	made.ref = heap_new ( from, kind::ERROR );
	made.ref->text = base::text ( message );
	made.ref->held = make_text ( from, type );

	return made;
}

void script::write_value ( const value& one, base::writer& out, bool quoted ) {
	write_value_in ( one, out, quoted, style::SSC );
}

void script::write_value_in ( const value& one, base::writer& out, bool quoted, style how ) {
	switch ( one.type ) {
		case kind::NONE:
			out.add ( how == style::PYTHON ? "None" : "null" );
			break;
		case kind::UNDEFINED:
			out.add ( "undefined" );
			break;
		case kind::BOOL:
			out.add ( how == style::PYTHON ? ( one.flag ? "True" : "False" ) : ( one.flag ? "true" : "false" ) );
			break;
		case kind::INT:
			out.number ( one.whole );
			break;
		case kind::REAL:
			base::write_shortest ( out, one.real );
			break;
		case kind::BIG:
			big_write ( one.flag, one.ref->digits, out );
			break;
		case kind::TEXT:
			if ( quoted && how == style::PYTHON )
				py_text_repr ( one.ref->text.get ( ), one.ref->text.size, out );
			else if ( quoted )
				base::write_quoted ( out, one.ref->text.get ( ) );
			else
				out.add ( one.ref->text.get ( ), one.ref->text.size );

			break;
		case kind::LIST:
			if ( one.ref->showing ) {
				out.add ( one.ref->frozen ? "(...)" : "[...]" );
				break;
			}

			one.ref->showing = true;
			out.add ( one.ref->frozen ? "(" : "[" );

			for ( int32_t i = 0; i < one.ref->items.count ( ); i++ ) {
				if ( i > 0 )
					out.add ( ", " );

				write_value_in ( one.ref->items [ i ], out, true, how );
			}

			out.add ( one.ref->frozen && one.ref->items.count ( ) == 1 ? ",)" : one.ref->frozen ? ")" : "]" );
			one.ref->showing = false;
			break;
		case kind::MAP:
			if ( one.ref->showing ) {
				out.add ( value_is_set ( one ) ? "set(...)" : "{...}" );
				break;
			}

			one.ref->showing = true;

			if ( value_is_set ( one ) ) {
				write_set_open ( one, out );

				for ( int32_t i = 0; i < one.ref->keys.count ( ); i++ ) {
					if ( i > 0 )
						out.add ( ", " );

					write_value_in ( one.ref->keys [ i ], out, true, how );
				}

				write_set_close ( one, out );
				one.ref->showing = false;
				break;
			}

			out.add ( "{" );

			for ( int32_t i = 0; i < one.ref->keys.count ( ); i++ ) {
				if ( i > 0 )
					out.add ( ", " );

				write_value_in ( one.ref->keys [ i ], out, true, how );
				out.add ( ": " );
				write_value_in ( one.ref->items [ i ], out, true, how );
			}

			out.add ( "}" );
			one.ref->showing = false;
			break;
		case kind::ERROR:
			if ( quoted && how == style::PYTHON && map_find_text ( *one.ref, "\x01#bare" ) >= 0 ) {
				out.add ( one.ref->held.ref->text.get ( ) ).add ( "()" );
			} else if ( quoted && how == style::PYTHON && map_find_text ( *one.ref, "\x01#args" ) >= 0 && one.ref->items [ map_find_text ( *one.ref, "\x01#args" ) ].type == kind::LIST ) {
				const value& kept = one.ref->items [ map_find_text ( *one.ref, "\x01#args" ) ];

				out.add ( one.ref->held.ref->text.get ( ) );

				if ( kept.ref->items.count ( ) == 1 ) {
					out.letter ( '(' );
					write_value_in ( kept.ref->items [ 0 ], out, true, how );
					out.letter ( ')' );
				} else {
					write_value_in ( kept, out, true, how );
				}
			} else if ( quoted && one.ref->held.ref->text.is ( "KeyError" ) ) {
				out.add ( "KeyError(" ).add ( one.ref->text.get ( ) ).add ( ")" );
			} else if ( quoted ) {
				out.add ( one.ref->held.ref->text.get ( ) ).add ( "(" );
				base::write_quoted_single ( out, one.ref->text.get ( ) );
				out.add ( ")" );
			} else {
				out.add ( one.ref->text.get ( ) );
			}

			break;
		case kind::CLASS:
			if ( one.ref->role == value_role_module )
				out.add ( "<module '" ).add ( one.ref->text.get ( ) ? one.ref->text.get ( ) : "" ).add ( "' (built-in)>" );
			else if ( how == style::PYTHON )
				out.add ( "<class '" ).add ( class_module ( one ) ).letter ( '.' ).add ( one.ref->text.get ( ) ? one.ref->text.get ( ) : "" ).add ( "'>" );
			else
				out.add ( "<class " ).add ( one.ref->text.get ( ) ? one.ref->text.get ( ) : "" ).add ( ">" );

			break;
		case kind::INSTANCE:
			if ( how == style::PYTHON )
				out.add ( "<" ).add ( one.ref->held.ref ? class_module ( one.ref->held ) : "__main__" ).letter ( '.' );
			else
				out.add ( "<" );

			out.add ( one.ref->held.ref && one.ref->held.ref->text.get ( ) ? one.ref->held.ref->text.get ( ) : "object" );

			if ( how == style::PYTHON ) {
				out.add ( " object at " );
				write_address ( one.ref, out );
				out.add ( ">" );
			} else {
				out.add ( " object>" );
			}

			break;
		case kind::GENERATOR:
			out.add ( "<generator object " ).add ( one.ref->text.get ( ) ? one.ref->text.get ( ) : "" );

			if ( how == style::PYTHON ) {
				out.add ( " at " );
				write_address ( one.ref, out );
			}

			out.add ( ">" );
			break;
		case kind::BYTES:
			write_bytes ( one, out );
			break;
		case kind::NATIVE:
			if ( how != style::PYTHON ) {
				out.add ( "<function>" );
				break;
			}

			if ( one.ref->role == value_role_type ) {
				out.add ( "<class '" ).add ( one.ref->text.get ( ) ? one.ref->text.get ( ) : "" ).add ( "'>" );
			} else if ( one.ref->role == value_role_constant ) {
				out.add ( one.ref->text.get ( ) ? one.ref->text.get ( ) : "" );
			} else if ( one.ref->bound ) {
				out.add ( "<built-in method " ).add ( one.ref->text.get ( ) ? one.ref->text.get ( ) : "" ).add ( " of " ).add ( type_name_in ( one.ref->held, style::PYTHON ) ).add ( " object at " );
				write_address ( one.ref->held.ref ? one.ref->held.ref : one.ref, out );
				out.add ( ">" );
			} else {
				const char* name = one.ref->text.get ( ) ? one.ref->text.get ( ) : "";
				int32_t dot = base::find ( name, "." );

				if ( dot > 0 )
					out.add ( "<method '" ).add ( name + dot + 1 ).add ( "' of '" ).add ( name, dot ).add ( "' objects>" );
				else
					out.add ( "<built-in function " ).add ( name ).add ( ">" );
			}

			break;
		case kind::FUNCTION:
			if ( how != style::PYTHON ) {
				out.add ( "<function>" );
				break;
			}

			if ( one.ref->bound && one.ref->held.type == kind::INSTANCE ) {
				out.add ( "<bound method " ).add ( one.ref->held.ref->held.ref && one.ref->held.ref->held.ref->text.get ( ) ? one.ref->held.ref->held.ref->text.get ( ) : "object" ).letter ( '.' ).add ( one.ref->text.get ( ) ? one.ref->text.get ( ) : "" ).add ( " of " );
				write_value_in ( one.ref->held, out, true, how );
				out.add ( ">" );
				break;
			}

			out.add ( "<function " ).add ( one.ref->text.get ( ) && one.ref->text.get ( ) [ 0 ] ? one.ref->text.get ( ) : "<lambda>" ).add ( " at " );
			write_address ( one.ref, out );
			out.add ( ">" );
			break;
		default:
			out.add ( "<function>" );
			break;
	}
}

int32_t script::map_find ( const object& map, const value& key ) {
	for ( int32_t i = 0; i < map.keys.count ( ); i++ )
		if ( same ( map.keys [ i ], key ) )
			return i;

	return -1;
}

const char* script::class_module ( const value& one ) {
	int32_t at = one.ref ? map_find_text ( *one.ref, "__module__" ) : -1;

	if ( at < 0 || one.ref->items [ at ].type != kind::TEXT || !one.ref->items [ at ].ref->text.get ( ) )
		return "__main__";

	return one.ref->items [ at ].ref->text.get ( );
}

int32_t script::map_find_text ( const object& map, const char* key ) {
	for ( int32_t i = 0; i < map.keys.count ( ); i++ )
		if ( map.keys [ i ].type == kind::TEXT && base::equal ( map.keys [ i ].ref->text.get ( ) ? map.keys [ i ].ref->text.get ( ) : "", key ) )
			return i;

	return -1;
}

script::value script::map_get ( const object& map, const char* key ) {
	for ( int32_t i = 0; i < map.keys.count ( ); i++ )
		if ( map.keys [ i ].type == kind::TEXT && base::equal ( map.keys [ i ].ref->text.get ( ), key ) )
			return map.items [ i ];

	return value ( );
}

void script::map_put ( object& map, const value& key, const value& item ) {
	int32_t at = map_find ( map, key );

	if ( at >= 0 ) {
		map.items [ at ] = item;

		return;
	}

	map.keys.push ( key );
	map.items.push ( item );
	map.keyed = map.keyed || value_holds_instance ( key );
}

bool script::value_holds_instance ( const value& one ) {
	if ( one.type == kind::INSTANCE )
		return true;

	if ( one.type == kind::LIST && one.ref->frozen )
		for ( const value& each : one.ref->items )
			if ( value_holds_instance ( each ) )
				return true;

	return false;
}

void script::map_put ( heap& from, object& map, const char* key, const value& item ) {
	map_put ( map, make_text ( from, key ), item );
}