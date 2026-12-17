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
	return code >= 0x20 && !( code >= 0x7f && code <= 0x9f ) && !( py_space ( code ) && code != ' ' ) && code != 0xad && !( code >= 0x200b && code <= 0x200f ) && !( code >= 0x202a && code <= 0x202e ) && !( code >= 0x2060 && code <= 0x206f ) && code != 0xfeff && !( code >= 0xd800 && code <= 0xf8ff );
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
	if ( ( code >= 0x09 && code <= 0x0d ) || ( code >= 0x1c && code <= 0x20 ) || code == 0x85 || code == 0xa0 || code == 0x1680 )
		return true;

	return ( code >= 0x2000 && code <= 0x200a ) || code == 0x2028 || code == 0x2029 || code == 0x202f || code == 0x205f || code == 0x3000;
}

bool script::py_line_break ( uint32_t code ) {
	return code == '\n' || code == '\r' || code == 0x0b || code == 0x0c || ( code >= 0x1c && code <= 0x1e ) || code == 0x85 || code == 0x2028 || code == 0x2029;
}

bool script::py_category ( uint32_t code, const char* name ) {
	base::list < uint32_t > ranges;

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

	return base::unicode_ranges ( name, ranges ) && base::unicode_in ( ranges, code );
}

void script::py_case ( const char* text, int32_t size, int32_t how, base::writer& out ) {
	bool cased_before = false;
	bool first = true;

	for ( int32_t i = 0; i < size; ) {
		int32_t used = py_point_length ( text, size, i );
		uint32_t code = py_point_at ( text, size, i );
		uint32_t upper = base::unicode_case ( code, true );
		uint32_t lower = base::unicode_case ( code, false );
		bool sharp = code == 0xdf;
		bool cased = upper != code || lower != code || sharp;
		bool raise = how == 1 || ( how == 2 && !cased_before ) || ( how == 3 && first ) || ( how == 4 && lower == code );
		uint32_t made = raise ? upper : lower;
		const char* special = nullptr;

		if ( sharp && raise )
			special = how == 2 || how == 3 ? "Ss" : "SS";
		else if ( sharp && how == 5 )
			special = "ss";

		if ( special )
			out.add ( special );
		else if ( made == code )
			out.add ( text + i, used );
		else
			py_point_put ( made, out );

		cased_before = cased;
		first = false;
		i += used;
	}
}