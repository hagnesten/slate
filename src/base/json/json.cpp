#include "base/json/json.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void base::json_blank ( json_reader& r ) {
	while ( r.at < r.end && ( *r.at == ' ' || *r.at == '\t' || *r.at == '\n' || *r.at == '\r' ) )
		r.at++;
}

bool base::json_word ( json_reader& r, const char* word ) {
	int32_t size = length ( word );

	if ( r.end - r.at < size )
		return false;

	for ( int32_t i = 0; i < size; i++ )
		if ( r.at [ i ] != word [ i ] )
			return false;

	r.at += size;

	return true;
}

uint32_t base::json_hex4 ( json_reader& r ) {
	uint32_t value = 0;

	if ( r.end - r.at < 4 ) {
		r.failed = true;

		return 0;
	}

	for ( int32_t i = 0; i < 4; i++ ) {
		char c = r.at [ i ];
		uint32_t digit = c >= '0' && c <= '9' ? static_cast < uint32_t > ( c - '0' ) : c >= 'a' && c <= 'f' ? static_cast < uint32_t > ( c - 'a' + 10 ) : c >= 'A' && c <= 'F' ? static_cast < uint32_t > ( c - 'A' + 10 ) : 99;

		if ( digit == 99 )
			r.failed = true;

		value = value * 16 + ( digit & 15 );
	}

	r.at += 4;

	return value;
}

void base::json_read_string ( json_reader& r, text& out ) {
	list < char > made;

	r.at++;

	while ( r.at < r.end && *r.at != '"' && !r.failed ) {
		char c = *r.at++;

		if ( static_cast < uint8_t > ( c ) < 0x20 ) {
			r.failed = true;

			break;
		}

		if ( c != '\\' ) {
			made.push ( c );

			continue;
		}

		if ( r.at >= r.end ) {
			r.failed = true;

			break;
		}

		char mark = *r.at++;

		if ( mark == 'n' )
			made.push ( '\n' );
		else if ( mark == 't' )
			made.push ( '\t' );
		else if ( mark == 'r' )
			made.push ( '\r' );
		else if ( mark == 'b' )
			made.push ( '\b' );
		else if ( mark == 'f' )
			made.push ( '\f' );
		else if ( mark == '"' || mark == '\\' || mark == '/' )
			made.push ( mark );
		else if ( mark == 'u' ) {
			uint32_t code = json_hex4 ( r );
			char packed [ 8 ];

			if ( code >= 0xD800 && code < 0xDC00 && r.end - r.at >= 6 && r.at [ 0 ] == '\\' && r.at [ 1 ] == 'u' ) {
				r.at += 2;

				uint32_t low = json_hex4 ( r );

				if ( low < 0xDC00 || low > 0xDFFF )
					r.failed = true;

				code = 0x10000 + ( ( code - 0xD800 ) << 10 ) + ( low - 0xDC00 );
			} else if ( code >= 0xD800 && code <= 0xDFFF ) {
				code = 0xFFFD;
			}

			int32_t used = put_code ( code, packed );

			for ( int32_t i = 0; i < used; i++ )
				made.push ( packed [ i ] );
		} else {
			r.failed = true;
		}
	}

	if ( r.at >= r.end || *r.at != '"' ) {
		r.failed = true;

		return;
	}

	r.at++;
	out.set ( made.data ( ), made.count ( ) );
}

void base::json_read_value ( json_reader& r, json& out ) {
	json_blank ( r );

	if ( r.at >= r.end || r.depth > 96 ) {
		r.failed = true;

		return;
	}

	char c = *r.at;

	if ( c == '"' ) {
		out.kind = json_kind::STRING;
		json_read_string ( r, out.string );

		return;
	}

	if ( c == '{' || c == '[' ) {
		char close = c == '{' ? '}' : ']';

		out.kind = c == '{' ? json_kind::OBJECT : json_kind::ARRAY;
		r.at++;
		r.depth++;
		json_blank ( r );

		if ( r.at < r.end && *r.at == close ) {
			r.at++;
			r.depth--;

			return;
		}

		while ( !r.failed ) {
			json_blank ( r );

			if ( c == '{' ) {
				text key;

				if ( r.at >= r.end || *r.at != '"' ) {
					r.failed = true;

					break;
				}

				json_read_string ( r, key );
				json_blank ( r );

				if ( r.failed || r.at >= r.end || *r.at != ':' ) {
					r.failed = true;

					break;
				}

				r.at++;
				out.keys.push ( key );
			}

			out.items.emplace ( );
			json_read_value ( r, out.items.back ( ) );
			json_blank ( r );

			if ( r.failed || r.at >= r.end ) {
				r.failed = true;

				break;
			}

			if ( *r.at == ',' ) {
				r.at++;

				continue;
			}

			if ( *r.at != close )
				r.failed = true;

			r.at++;

			break;
		}

		r.depth--;

		return;
	}

	if ( json_word ( r, "true" ) ) {
		out.kind = json_kind::FLAG;
		out.flag = true;

		return;
	}

	if ( json_word ( r, "false" ) ) {
		out.kind = json_kind::FLAG;

		return;
	}

	if ( json_word ( r, "null" ) )
		return;

	char digits [ 64 ];
	int32_t n = 0;

	while ( r.at < r.end && n < 63 && ( ( *r.at >= '0' && *r.at <= '9' ) || *r.at == '-' || *r.at == '+' || *r.at == '.' || *r.at == 'e' || *r.at == 'E' ) )
		digits [ n++ ] = *r.at++;

	digits [ n ] = 0;
	out.kind = json_kind::NUMBER;

	if ( n == 0 || !parse_number ( digits, out.number ) )
		r.failed = true;
}

bool base::json_parse ( const char* from, int32_t size, json& out ) {
	json_reader r;

	r.at = from;
	r.end = from + size;
	out = json { };
	json_read_value ( r, out );
	json_blank ( r );

	return !r.failed && r.at == r.end;
}

void base::json_write_string ( const char* from, writer& out ) {
	out.letter ( '"' );

	for ( int32_t i = 0; from && from [ i ]; i++ ) {
		char c = from [ i ];

		if ( c == '"' )
			out.add ( "\\\"" );
		else if ( c == '\\' )
			out.add ( "\\\\" );
		else if ( c == '\n' )
			out.add ( "\\n" );
		else if ( c == '\r' )
			out.add ( "\\r" );
		else if ( c == '\t' )
			out.add ( "\\t" );
		else if ( static_cast < uint8_t > ( c ) < 0x20 )
			out.add ( "\\u" ).hex ( static_cast < uint8_t > ( c ), 4 );
		else
			out.letter ( c );
	}

	out.letter ( '"' );
}

void base::json_write ( const json& value, writer& out ) {
	if ( value.kind == json_kind::NOTHING )
		out.add ( "null" );

	if ( value.kind == json_kind::FLAG )
		out.add ( value.flag ? "true" : "false" );

	if ( value.kind == json_kind::STRING )
		json_write_string ( value.string.get ( ), out );

	if ( value.kind == json_kind::NUMBER ) {
		double whole = static_cast < double > ( static_cast < int64_t > ( value.number ) );

		if ( value.number - value.number != 0.0 ) {
			out.add ( "null" );
		} else if ( whole == value.number && value.number > -9.0e15 && value.number < 9.0e15 ) {
			out.number ( static_cast < int64_t > ( value.number ) );
		} else {
			writer digits;

			digits.fixed ( value.number, 6 );

			int32_t keep = digits.size ( );
			const char* made = digits.get ( );

			while ( keep > 1 && made [ keep - 1 ] == '0' && made [ keep - 2 ] != '.' )
				keep--;

			out.add ( made, keep );
		}
	}

	if ( value.kind == json_kind::ARRAY || value.kind == json_kind::OBJECT ) {
		bool object = value.kind == json_kind::OBJECT;

		out.letter ( object ? '{' : '[' );

		for ( int32_t i = 0; i < value.items.count ( ); i++ ) {
			if ( i > 0 )
				out.letter ( ',' );

			if ( object ) {
				json_write_string ( value.keys [ i ].get ( ), out );
				out.letter ( ':' );
			}

			json_write ( value.items [ i ], out );
		}

		out.letter ( object ? '}' : ']' );
	}
}

const base::json* base::json_find ( const json& object, const char* key ) {
	if ( object.kind != json_kind::OBJECT )
		return nullptr;

	for ( int32_t i = 0; i < object.keys.count ( ); i++ )
		if ( object.keys [ i ].is ( key ) )
			return &object.items [ i ];

	return nullptr;
}

base::json& base::json_set ( json& object, const char* key ) {
	if ( object.kind != json_kind::OBJECT ) {
		object = json { };
		object.kind = json_kind::OBJECT;
	}

	for ( int32_t i = 0; i < object.keys.count ( ); i++ )
		if ( object.keys [ i ].is ( key ) )
			return object.items [ i ];

	object.keys.push ( text ( key ) );
	object.items.emplace ( );

	return object.items.back ( );
}

base::json& base::json_add ( json& array ) {
	if ( array.kind != json_kind::ARRAY ) {
		array = json { };
		array.kind = json_kind::ARRAY;
	}

	array.items.emplace ( );

	return array.items.back ( );
}

base::json& base::json_put ( json& object, const char* key, const char* value ) {
	json& slot = json_set ( object, key );

	slot = json { };
	slot.kind = json_kind::STRING;
	slot.string = text ( value );

	return slot;
}

base::json& base::json_put ( json& object, const char* key, double value ) {
	json& slot = json_set ( object, key );

	slot = json { };
	slot.kind = json_kind::NUMBER;
	slot.number = value;

	return slot;
}

base::json& base::json_put ( json& object, const char* key, bool value ) {
	json& slot = json_set ( object, key );

	slot = json { };
	slot.kind = json_kind::FLAG;
	slot.flag = value;

	return slot;
}

const char* base::json_text ( const json& object, const char* key, const char* otherwise ) {
	const json* found = json_find ( object, key );

	return found && found->kind == json_kind::STRING ? found->string.get ( ) : otherwise;
}

double base::json_number ( const json& object, const char* key, double otherwise ) {
	const json* found = json_find ( object, key );

	return found && found->kind == json_kind::NUMBER ? found->number : otherwise;
}

bool base::json_flag ( const json& object, const char* key, bool otherwise ) {
	const json* found = json_find ( object, key );

	return found && found->kind == json_kind::FLAG ? found->flag : otherwise;
}