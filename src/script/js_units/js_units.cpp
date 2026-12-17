#include "script/js_units/js_units.h"
#include "base/strings/strings.h"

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
	if ( code < 0x80 ) {
		if ( upper && code >= 'a' && code <= 'z' )
			return code - 32;

		if ( !upper && code >= 'A' && code <= 'Z' )
			return code + 32;

		return code;
	}

	if ( code == 0xd7 || code == 0xf7 || code == 0x3a2 )
		return code;

	if ( upper && code == 0xff )
		return 0x178;

	if ( !upper && code == 0x178 )
		return 0xff;

	if ( upper && code == 0xb5 )
		return 0x39c;

	if ( upper && code == 0x3c2 )
		return 0x3a3;

	if ( upper && code == 0x131 )
		return 'I';

	if ( upper && code == 0x17f )
		return 'S';

	if ( !upper && code == 0x130 )
		return 'i';

	if ( !upper && code == 0x1e9e )
		return 0xdf;

	const uint32_t pairs [ 11 ] [ 3 ] = { { 0xc0, 0xde, 0x20 }, { 0x391, 0x3a9, 0x20 }, { 0x410, 0x42f, 0x20 }, { 0x400, 0x40f, 0x50 }, { 0x531, 0x556, 0x30 }, { 0xff21, 0xff3a, 0x20 }, { 0x388, 0x38a, 0x25 }, { 0x38e, 0x38f, 0x3f }, { 0x386, 0x386, 0x26 }, { 0x38c, 0x38c, 0x40 }, { 0x10a0, 0x10c5, 0x1c60 } };

	for ( const uint32_t* each : pairs ) {
		if ( upper && code >= each [ 0 ] + each [ 2 ] && code <= each [ 1 ] + each [ 2 ] )
			return code - each [ 2 ];

		if ( !upper && code >= each [ 0 ] && code <= each [ 1 ] )
			return code + each [ 2 ];
	}

	const uint32_t alternating [ 10 ] [ 2 ] = { { 0x100, 0x137 }, { 0x14a, 0x177 }, { 0x460, 0x481 }, { 0x48a, 0x4bf }, { 0x4d0, 0x52f }, { 0x1e00, 0x1e95 }, { 0x1ea0, 0x1eff }, { 0x1f0, 0x1f0 }, { 0x1fa, 0x1ff }, { 0x200, 0x233 } };

	for ( const uint32_t* each : alternating ) {
		if ( code < each [ 0 ] || code > each [ 1 ] || each [ 0 ] == each [ 1 ] )
			continue;

		bool lower = ( code - each [ 0 ] ) % 2 == 1;

		if ( upper && lower )
			return code - 1;

		if ( !upper && !lower )
			return code + 1;

		return code;
	}

	const uint32_t odd [ 3 ] [ 2 ] = { { 0x139, 0x148 }, { 0x179, 0x17e }, { 0x4c1, 0x4ce } };

	for ( const uint32_t* each : odd ) {
		if ( code < each [ 0 ] || code > each [ 1 ] )
			continue;

		bool lower = ( code - each [ 0 ] ) % 2 == 1;

		if ( upper && lower )
			return code - 1;

		if ( !upper && !lower )
			return code + 1;

		return code;
	}

	return code;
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