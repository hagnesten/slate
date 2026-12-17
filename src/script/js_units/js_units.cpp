#include "script/js_units/js_units.h"
#include "base/strings/strings.h"
#include "base/unicode/unicode.h"

bool script::js_wide ( const value& text ) {
	if ( text.type != kind::TEXT || !text.ref )
		return false;

	if ( text.ref->lock != 0 )
		return text.ref->lock == 2;

	const char* bytes = text.ref->text.get ( );
	bool wide = false;

	for ( int32_t i = 0; bytes && i < text.ref->text.size && !wide; i++ )
		wide = static_cast < uint8_t > ( bytes [ i ] ) >= 0x80;

	text.ref->lock = wide ? 2 : 1;

	return wide;
}

int32_t script::js_unit_count ( const value& text ) {
	if ( !js_wide ( text ) )
		return text.ref->text.size;

	return js_units_in ( text.ref->text.get ( ), text.ref->text.size );
}

int32_t script::js_code_size ( const char* text, int32_t size, int32_t byte ) {
	uint8_t lead = static_cast < uint8_t > ( text [ byte ] );
	int32_t used = lead < 0x80 ? 1 : ( lead & 0xe0 ) == 0xc0 ? 2 : ( lead & 0xf0 ) == 0xe0 ? 3 : ( lead & 0xf8 ) == 0xf0 ? 4 : 1;

	return byte + used > size ? size - byte : used;
}

int32_t script::js_units_in ( const char* text, int32_t size ) {
	int32_t units = 0;

	for ( int32_t i = 0; i < size; ) {
		int32_t used = js_code_size ( text, size, i );

		units += used == 4 ? 2 : 1;
		i += used;
	}

	return units;
}

int32_t script::js_unit_byte ( const char* text, int32_t size, int64_t unit ) {
	int64_t at = 0;

	for ( int32_t i = 0; i < size; ) {
		int32_t used = js_code_size ( text, size, i );
		int32_t units = used == 4 ? 2 : 1;

		if ( at + units > unit )
			return i;

		at += units;
		i += used;
	}

	return size;
}

int32_t script::js_byte_unit ( const char* text, int32_t size, int32_t byte ) {
	int32_t units = 0;

	for ( int32_t i = 0; i < size && i < byte; ) {
		int32_t used = js_code_size ( text, size, i );

		units += used == 4 ? 2 : 1;
		i += used;
	}

	return units;
}

int64_t script::js_unit_value ( const char* text, int32_t size, int64_t unit ) {
	int64_t at = 0;

	for ( int32_t i = 0; i < size; ) {
		int32_t used = js_code_size ( text, size, i );
		uint32_t code = 0;

		base::next_code ( text + i, code );

		if ( used == 4 ) {
			if ( unit == at )
				return 0xd800 + ( ( code - 0x10000 ) >> 10 );

			if ( unit == at + 1 )
				return 0xdc00 + ( ( code - 0x10000 ) & 0x3ff );

			at += 2;
		} else {
			if ( unit == at )
				return code;

			at++;
		}

		i += used;
	}

	return -1;
}

void script::js_put_unit ( uint32_t unit, base::writer& out ) {
	char bytes [ 4 ];

	out.add ( bytes, base::put_code ( unit, bytes ) );
}

void script::js_unit_slice ( const char* text, int32_t size, int64_t from, int64_t to, base::writer& out ) {
	int64_t at = 0;

	for ( int32_t i = 0; i < size && at < to; ) {
		int32_t used = js_code_size ( text, size, i );

		if ( used == 4 ) {
			uint32_t code = 0;

			base::next_code ( text + i, code );

			if ( at >= from && at + 1 < to )
				out.add ( text + i, used );
			else if ( at >= from )
				js_put_unit ( 0xd800 + ( ( code - 0x10000 ) >> 10 ), out );
			else if ( at + 1 >= from )
				js_put_unit ( 0xdc00 + ( ( code - 0x10000 ) & 0x3ff ), out );

			at += 2;
		} else {
			if ( at >= from )
				out.add ( text + i, used );

			at++;
		}

		i += used;
	}
}

uint32_t script::js_case_code ( uint32_t code, bool upper ) {
	return base::unicode_case ( code, upper );
}

void script::js_case_text ( const char* text, int32_t size, bool upper, base::writer& out ) {
	for ( int32_t i = 0; i < size; ) {
		int32_t used = js_code_size ( text, size, i );
		uint32_t code = 0;

		base::next_code ( text + i, code );

		if ( upper && code == 0xdf ) {
			out.add ( "SS" );
		} else if ( used == 1 ) {
			out.letter ( static_cast < char > ( js_case_code ( code, upper ) ) );
		} else {
			uint32_t made = js_case_code ( code, upper );

			if ( made == code )
				out.add ( text + i, used );
			else
				js_put_unit ( made, out );
		}

		i += used;
	}
}

void script::js_code_points ( heap& memory, const value& text, base::list < value >& out ) {
	const char* bytes = text.ref->text.get ( ) ? text.ref->text.get ( ) : "";
	int32_t size = text.ref->text.size;

	for ( int32_t i = 0; i < size; ) {
		int32_t used = js_code_size ( bytes, size, i );

		out.push ( make_text ( memory, bytes + i, used ) );
		i += used;
	}
}

bool script::js_space_code ( uint32_t code ) {
	if ( code == ' ' || ( code >= 0x09 && code <= 0x0d ) || code == 0xa0 || code == 0x1680 || code == 0x2028 || code == 0x2029 || code == 0x202f || code == 0x205f || code == 0x3000 || code == 0xfeff )
		return true;

	return code >= 0x2000 && code <= 0x200a;
}