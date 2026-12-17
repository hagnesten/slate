#include "script/py_text/py_text.h"
#include "base/strings/strings.h"
#include "base/unicode/unicode.h"

bool script::py_text_plain ( const char* text, int32_t size ) {
	for ( int32_t i = 0; i < size; i++ )
		if ( static_cast < uint8_t > ( text [ i ] ) >= 0x80 )
			return false;

	return true;
}

int32_t script::py_point_length ( const char* text, int32_t size, int32_t byte ) {
	uint8_t lead = static_cast < uint8_t > ( text [ byte ] );
	int32_t used = lead < 0x80 ? 1 : ( lead & 0xe0 ) == 0xc0 ? 2 : ( lead & 0xf0 ) == 0xe0 ? 3 : ( lead & 0xf8 ) == 0xf0 ? 4 : 1;

	return byte + used > size ? size - byte : used;
}

int32_t script::py_point_back ( const char* text, int32_t byte ) {
	int32_t at = byte - 1;

	while ( at > 0 && ( static_cast < uint8_t > ( text [ at ] ) & 0xc0 ) == 0x80 )
		at--;

	return at < 0 ? 0 : at;
}

bool script::py_text_holds ( const char* set, int32_t set_size, const char* piece, int32_t used ) {
	for ( int32_t i = 0; i < set_size; ) {
		int32_t step = py_point_length ( set, set_size, i );
		bool same = step == used;

		for ( int32_t k = 0; k < used && same; k++ )
			same = set [ i + k ] == piece [ k ];

		if ( same )
			return true;

		i += step;
	}

	return false;
}

int32_t script::py_points ( const char* text, int32_t size ) {
	int32_t count = 0;

	for ( int32_t i = 0; i < size; i++ )
		if ( ( static_cast < uint8_t > ( text [ i ] ) & 0xc0 ) != 0x80 )
			count++;

	return count;
}

int32_t script::py_point_byte ( const char* text, int32_t size, int64_t index ) {
	int64_t seen = 0;

	if ( index <= 0 )
		return 0;

	for ( int32_t i = 0; i < size; ) {
		if ( seen == index )
			return i;

		i += py_point_length ( text, size, i );
		seen++;
	}

	return size;
}

int32_t script::py_byte_point ( const char* text, int32_t size, int32_t byte ) {
	int32_t count = 0;

	for ( int32_t i = 0; i < byte && i < size; i++ )
		if ( ( static_cast < uint8_t > ( text [ i ] ) & 0xc0 ) != 0x80 )
			count++;

	return count;
}

uint32_t script::py_point_at ( const char* text, int32_t size, int32_t byte ) {
	uint32_t code = 0;

	if ( byte >= size )
		return 0;

	base::next_code ( text + byte, code );

	return code;
}

void script::py_point_put ( uint32_t code, base::writer& out ) {
	char bytes [ 4 ];
	int32_t used = base::put_code ( code, bytes );

	out.add ( bytes, used );
}

void script::py_points_of ( heap& memory, const char* text, int32_t size, base::list < value >& out ) {
	for ( int32_t i = 0; i < size; ) {
		int32_t used = py_point_length ( text, size, i );

		out.push ( make_text ( memory, text + i, used ) );
		i += used;
	}
}

bool script::py_printable ( uint32_t code ) {
	if ( code < 0x80 )
		return code >= 0x20 && code < 0x7f;

	return base::unicode_is ( base::unicode_property::PRINTABLE, code );
}

void script::py_text_repr ( const char* text, int32_t size, base::writer& out ) {
	bool single = false;
	bool twice = false;

	for ( int32_t i = 0; i < size; i++ ) {
		single = single || text [ i ] == '\'';
		twice = twice || text [ i ] == '"';
	}

	char quote = single && !twice ? '"' : '\'';

	out.letter ( quote );

	for ( int32_t at = 0; at < size; ) {
		int32_t used = py_point_length ( text, size, at );
		uint32_t code = py_point_at ( text, size, at );

		if ( code == static_cast < uint32_t > ( quote ) || code == '\\' )
			out.letter ( '\\' ).letter ( static_cast < char > ( code ) );
		else if ( code == '\n' )
			out.add ( "\\n" );
		else if ( code == '\t' )
			out.add ( "\\t" );
		else if ( code == '\r' )
			out.add ( "\\r" );
		else if ( !py_printable ( code ) && code < 0x100 )
			out.add ( "\\x" ).hex ( code, 2 );
		else if ( !py_printable ( code ) && code < 0x10000 )
			out.add ( "\\u" ).hex ( code, 4 );
		else if ( !py_printable ( code ) )
			out.add ( "\\U" ).hex ( code, 8 );
		else
			out.add ( text + at, used );

		at += used;
	}

	out.letter ( quote );
}

bool script::py_space ( uint32_t code ) {
	if ( code < 0x80 )
		return ( code >= 0x09 && code <= 0x0d ) || ( code >= 0x1c && code <= 0x20 );

	return base::unicode_is ( base::unicode_property::SPACE, code );
}

bool script::py_line_break ( uint32_t code ) {
	return code == '\n' || code == '\r' || code == 0x0b || code == 0x0c || ( code >= 0x1c && code <= 0x1e ) || code == 0x85 || code == 0x2028 || code == 0x2029;
}

bool script::py_category ( uint32_t code, const char* name ) {
	if ( code < 0x80 ) {
		if ( base::equal ( name, "L" ) )
			return ( code >= 'a' && code <= 'z' ) || ( code >= 'A' && code <= 'Z' );

		if ( base::equal ( name, "Nd" ) || base::equal ( name, "N" ) )
			return code >= '0' && code <= '9';

		if ( base::equal ( name, "Lu" ) )
			return code >= 'A' && code <= 'Z';

		if ( base::equal ( name, "Ll" ) )
			return code >= 'a' && code <= 'z';
	}

	return base::unicode_category_in ( code, base::unicode_category_mask ( name ) );
}

void script::py_ascii_number ( const char* text, int32_t size, base::writer& out ) {
	base::writer plain;
	int32_t first = 0;

	for ( int32_t i = 0; i < size; i += py_point_length ( text, size, i ) ) {
		uint32_t code = py_point_at ( text, size, i );
		int32_t digit = code >= 0x80 ? base::unicode_decimal ( code ) : -1;

		if ( py_space ( code ) )
			plain.letter ( ' ' );
		else if ( digit >= 0 )
			plain.letter ( static_cast < char > ( '0' + digit ) );
		else if ( code >= 0x80 )
			plain.letter ( '?' );
		else
			plain.letter ( static_cast < char > ( code ) );
	}

	int32_t last = plain.size ( );
	const char* made = last > 0 ? plain.get ( ) : "";

	while ( first < last && made [ first ] == ' ' )
		first++;

	while ( last > first && made [ last - 1 ] == ' ' )
		last--;

	out.add ( made + first, last - first );
}

uint32_t script::py_sigma ( const char* text, int32_t size, int32_t at ) {
	uint32_t code = 0;
	bool found = false;

	for ( int32_t j = at; j > 0 && !found; ) {
		j = py_point_back ( text, j );
		code = py_point_at ( text, size, j );
		found = !base::unicode_is ( base::unicode_property::IGNORABLE, code );
	}

	bool final = found && base::unicode_is ( base::unicode_property::CASED, code );

	for ( int32_t j = at + py_point_length ( text, size, at ); final && j < size; j += py_point_length ( text, size, j ) ) {
		code = py_point_at ( text, size, j );

		if ( !base::unicode_is ( base::unicode_property::IGNORABLE, code ) ) {
			final = !base::unicode_is ( base::unicode_property::CASED, code );
			break;
		}
	}

	return final ? 0x3C2 : 0x3C3;
}

void script::py_case ( const char* text, int32_t size, int32_t how, base::writer& out ) {
	bool previous = false;

	for ( int32_t i = 0; i < size; ) {
		int32_t used = py_point_length ( text, size, i );
		uint32_t code = py_point_at ( text, size, i );
		int32_t kind = how == 0 ? 0 : how == 1 ? 1 : how == 5 ? 3 : -1;
		uint32_t made [ 3 ] = { code, 0, 0 };
		int32_t count = 1;

		if ( how == 2 ) {
			kind = previous ? 0 : 2;
			previous = base::unicode_is ( base::unicode_property::CASED, code );
		} else if ( how == 3 ) {
			kind = i == 0 ? 2 : 0;
		} else if ( how == 4 ) {
			kind = base::unicode_is ( base::unicode_property::UPPERCASE, code ) ? 0 : base::unicode_is ( base::unicode_property::LOWERCASE, code ) ? 1 : -1;
		}

		if ( kind == 0 && code == 0x3A3 )
			made [ 0 ] = py_sigma ( text, size, i );
		else if ( kind >= 0 )
			count = base::unicode_full_case ( code, kind, made );

		if ( count == 1 && made [ 0 ] == code )
			out.add ( text + i, used );
		else
			for ( int32_t k = 0; k < count; k++ )
				py_point_put ( made [ k ], out );

		i += used;
	}
}