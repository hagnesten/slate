#include "base/strings/strings.h"
#include "base/bigint/bigint.h"
#include "base/writer/writer.h"

int32_t base::length ( const char* text ) {
	int32_t n = 0;

	while ( text && text [ n ] )
		n++;

	return n;
}

bool base::equal ( const char* a, const char* b ) {
	if ( !a || !b )
		return a == b;

	while ( *a && *a == *b ) {
		a++;
		b++;
	}

	return *a == *b;
}

char base::lower ( char letter ) {
	return letter >= 'A' && letter <= 'Z' ? static_cast < char > ( letter + 32 ) : letter;
}

char base::upper ( char letter ) {
	return letter >= 'a' && letter <= 'z' ? static_cast < char > ( letter - 32 ) : letter;
}

bool base::equal_loose ( const char* a, const char* b ) {
	if ( !a || !b )
		return a == b;

	while ( *a && lower ( *a ) == lower ( *b ) ) {
		a++;
		b++;
	}

	return lower ( *a ) == lower ( *b );
}

bool base::equal_words ( const char* a, const char* b ) {
	if ( !a || !b )
		return a == b;

	for ( ; *a && *b; a++, b++ ) {
		char left = *a == '_' ? ' ' : lower ( *a );
		char right = *b == '_' ? ' ' : lower ( *b );

		if ( left != right )
			return false;
	}

	return *a == *b;
}

bool base::starts ( const char* text, const char* head ) {
	if ( !text || !head )
		return false;

	while ( *head )
		if ( *text++ != *head++ )
			return false;

	return true;
}

bool base::ends ( const char* text, const char* tail ) {
	int32_t whole = length ( text );
	int32_t part = length ( tail );

	return text && tail && part <= whole && equal ( text + whole - part, tail );
}

bool base::ends_loose ( const char* text, const char* tail ) {
	int32_t whole = length ( text );
	int32_t part = length ( tail );

	return text && tail && part <= whole && equal_loose ( text + whole - part, tail );
}

int32_t base::find ( const char* text, const char* part ) {
	if ( !text || !part )
		return no_index;

	for ( int32_t i = 0; text [ i ]; i++ )
		if ( starts ( text + i, part ) )
			return i;

	return no_index;
}

int32_t base::find_loose ( const char* text, const char* part ) {
	if ( !text || !part )
		return no_index;

	for ( int32_t i = 0; text [ i ] || !part [ 0 ]; i++ ) {
		int32_t k = 0;

		while ( part [ k ] && text [ i + k ] && lower ( text [ i + k ] ) == lower ( part [ k ] ) )
			k++;

		if ( !part [ k ] )
			return i;
	}

	return no_index;
}

const char* base::skip_blank ( const char* text ) {
	while ( text && ( *text == ' ' || *text == '\t' || *text == '\r' || *text == '\n' ) )
		text++;

	return text;
}

bool base::parse_whole ( const char* text, int64_t& out ) {
	text = skip_blank ( text );

	if ( !text )
		return false;

	bool minus = *text == '-';

	if ( *text == '-' || *text == '+' )
		text++;

	if ( *text < '0' || *text > '9' )
		return false;

	int64_t value = 0;

	while ( *text >= '0' && *text <= '9' )
		value = value * 10 + ( *text++ - '0' );

	out = minus ? -value : value;

	return true;
}

bool base::parse_whole_checked ( const char* text, int64_t& out ) {
	text = skip_blank ( text );

	if ( !text )
		return false;

	bool minus = *text == '-';

	if ( *text == '-' || *text == '+' )
		text++;

	if ( *text < '0' || *text > '9' )
		return false;

	uint64_t value = 0;
	uint64_t limit = minus ? 0x8000000000000000ull : 0x7fffffffffffffffull;

	while ( *text >= '0' && *text <= '9' ) {
		uint64_t digit = static_cast < uint64_t > ( *text++ - '0' );

		if ( value > ( limit - digit ) / 10 )
			return false;

		value = value * 10 + digit;
	}

	text = skip_blank ( text );

	if ( text && *text )
		return false;

	out = minus ? static_cast < int64_t > ( 0ull - value ) : static_cast < int64_t > ( value );

	return true;
}

bool base::parse_number ( const char* text, double& out ) {
	text = skip_blank ( text );

	if ( !text )
		return false;

	bool minus = *text == '-';

	if ( *text == '-' || *text == '+' )
		text++;

	bool any = false;
	writer digits;
	int64_t exponent = 0;

	while ( *text >= '0' && *text <= '9' ) {
		digits.letter ( *text++ );
		any = true;
	}

	if ( *text == '.' ) {
		text++;

		while ( *text >= '0' && *text <= '9' ) {
			digits.letter ( *text++ );
			exponent--;
			any = true;
		}
	}

	if ( any && ( *text == 'e' || *text == 'E' ) ) {
		int64_t power = 0;

		if ( parse_whole ( text + 1, power ) )
			exponent += power < -100000 ? -100000 : power > 100000 ? 100000 : power;
	}

	if ( !any )
		return false;

	double value = big_decimal_real ( digits.get ( ), static_cast < int32_t > ( digits.size ( ) ), exponent );

	out = minus ? -value : value;

	return true;
}

int32_t base::next_code ( const char* text, uint32_t& code ) {
	const uint8_t* at = reinterpret_cast < const uint8_t* > ( text );

	code = 0;

	if ( !at || !at [ 0 ] )
		return 0;

	if ( at [ 0 ] < 0x80 ) {
		code = at [ 0 ];

		return 1;
	}

	int32_t more = at [ 0 ] >= 0xF0 ? 3 : at [ 0 ] >= 0xE0 ? 2 : at [ 0 ] >= 0xC0 ? 1 : 0;

	if ( more == 0 ) {
		code = 0xFFFD;

		return 1;
	}

	code = at [ 0 ] & ( 0x3F >> more );

	for ( int32_t i = 1; i <= more; i++ ) {
		if ( ( at [ i ] & 0xC0 ) != 0x80 ) {
			code = 0xFFFD;

			return i;
		}

		code = ( code << 6 ) | ( at [ i ] & 0x3F );
	}

	return more + 1;
}

int32_t base::put_code ( uint32_t code, char* out ) {
	if ( code < 0x80 ) {
		out [ 0 ] = static_cast < char > ( code );

		return 1;
	}

	if ( code < 0x800 ) {
		out [ 0 ] = static_cast < char > ( 0xC0 | ( code >> 6 ) );
		out [ 1 ] = static_cast < char > ( 0x80 | ( code & 0x3F ) );

		return 2;
	}

	if ( code < 0x10000 ) {
		out [ 0 ] = static_cast < char > ( 0xE0 | ( code >> 12 ) );
		out [ 1 ] = static_cast < char > ( 0x80 | ( ( code >> 6 ) & 0x3F ) );
		out [ 2 ] = static_cast < char > ( 0x80 | ( code & 0x3F ) );

		return 3;
	}

	out [ 0 ] = static_cast < char > ( 0xF0 | ( code >> 18 ) );
	out [ 1 ] = static_cast < char > ( 0x80 | ( ( code >> 12 ) & 0x3F ) );
	out [ 2 ] = static_cast < char > ( 0x80 | ( ( code >> 6 ) & 0x3F ) );
	out [ 3 ] = static_cast < char > ( 0x80 | ( code & 0x3F ) );

	return 4;
}

int32_t base::widen ( const char* text, wchar_t* out, int32_t room ) {
	int32_t n = 0;

	while ( text && *text && n + 2 < room ) {
		uint32_t code = 0;

		text += next_code ( text, code );

		if ( code >= 0x10000 && sizeof ( wchar_t ) == 2 ) {
			code -= 0x10000;
			out [ n++ ] = static_cast < wchar_t > ( 0xD800 + ( code >> 10 ) );
			out [ n++ ] = static_cast < wchar_t > ( 0xDC00 + ( code & 0x3FF ) );
		} else
			out [ n++ ] = static_cast < wchar_t > ( code );
	}

	if ( room > 0 )
		out [ n ] = 0;

	return n;
}

int32_t base::narrow ( const wchar_t* text, char* out, int32_t room ) {
	int32_t n = 0;

	while ( text && *text && n + 5 < room ) {
		uint32_t code = static_cast < uint32_t > ( *text++ ) & 0xFFFF;

		if ( code >= 0xD800 && code < 0xDC00 && *text ) {
			uint32_t low = static_cast < uint32_t > ( *text++ ) & 0xFFFF;

			code = 0x10000 + ( ( code - 0xD800 ) << 10 ) + ( low - 0xDC00 );
		}

		n += put_code ( code, out + n );
	}

	if ( room > 0 )
		out [ n ] = 0;

	return n;
}

int32_t base::suggestion_cost ( char a, char b ) {
	if ( ( a & 31 ) != ( b & 31 ) )
		return 2;

	if ( a == b )
		return 0;

	return lower ( a ) == lower ( b ) ? 1 : 2;
}

int32_t base::suggestion_distance ( const char* a, const char* b, int32_t limit ) {
	int32_t a_size = length ( a );
	int32_t b_size = length ( b );

	while ( a_size > 0 && b_size > 0 && *a == *b ) {
		a++;
		b++;
		a_size--;
		b_size--;
	}

	while ( a_size > 0 && b_size > 0 && a [ a_size - 1 ] == b [ b_size - 1 ] ) {
		a_size--;
		b_size--;
	}

	if ( a_size == 0 || b_size == 0 )
		return ( a_size + b_size ) * 2;

	if ( a_size > 40 || b_size > 40 )
		return limit + 1;

	if ( b_size < a_size ) {
		const char* swap = a;
		int32_t swap_size = a_size;

		a = b;
		a_size = b_size;
		b = swap;
		b_size = swap_size;
	}

	if ( ( b_size - a_size ) * 2 > limit )
		return limit + 1;

	int32_t row [ 41 ] = { };
	int32_t result = 0;

	for ( int32_t i = 0; i < a_size; i++ )
		row [ i ] = ( i + 1 ) * 2;

	for ( int32_t j = 0; j < b_size; j++ ) {
		int32_t distance = j * 2;
		int32_t smallest = 1 << 30;

		result = distance;

		for ( int32_t i = 0; i < a_size; i++ ) {
			int32_t swapped = distance + suggestion_cost ( b [ j ], a [ i ] );

			distance = row [ i ];

			int32_t moved = ( result < distance ? result : distance ) + 2;

			result = moved < swapped ? moved : swapped;
			row [ i ] = result;

			if ( result < smallest )
				smallest = result;
		}

		if ( smallest > limit )
			return limit + 1;
	}

	return result;
}

int32_t base::suggestion_limit ( const char* a, const char* b ) {
	return ( length ( a ) + length ( b ) + 3 ) * 2 / 6;
}