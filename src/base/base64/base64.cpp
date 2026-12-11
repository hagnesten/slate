#include "base/base64/base64.h"

void base::base64_write ( const uint8_t* data, int64_t size, writer& out ) {
	const char* marks = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

	for ( int64_t i = 0; i < size; i += 3 ) {
		uint32_t a = data [ i ];
		uint32_t b = i + 1 < size ? data [ i + 1 ] : 0;
		uint32_t c = i + 2 < size ? data [ i + 2 ] : 0;
		uint32_t three = ( a << 16 ) | ( b << 8 ) | c;

		out.letter ( marks [ ( three >> 18 ) & 63 ] );
		out.letter ( marks [ ( three >> 12 ) & 63 ] );
		out.letter ( i + 1 < size ? marks [ ( three >> 6 ) & 63 ] : '=' );
		out.letter ( i + 2 < size ? marks [ three & 63 ] : '=' );
	}
}

bool base::base64_read ( const char* text, list < uint8_t >& out ) {
	uint32_t held = 0;
	int32_t bits = 0;

	out.clear ( );

	for ( int32_t i = 0; text && text [ i ] && text [ i ] != '='; i++ ) {
		char c = text [ i ];
		int32_t value = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;

		if ( c == '\n' || c == '\r' )
			continue;

		if ( value < 0 )
			return false;

		held = ( held << 6 ) | static_cast < uint32_t > ( value );
		bits += 6;

		if ( bits >= 8 ) {
			bits -= 8;
			out.push ( static_cast < uint8_t > ( held >> bits ) );
		}
	}

	return true;
}