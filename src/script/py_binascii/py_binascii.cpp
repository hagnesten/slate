#include "script/py_binascii/py_binascii.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t script::py_base64_digit ( char letter ) {
	if ( letter >= 'A' && letter <= 'Z' )
		return letter - 'A';

	if ( letter >= 'a' && letter <= 'z' )
		return letter - 'a' + 26;

	if ( letter >= '0' && letter <= '9' )
		return letter - '0' + 52;

	return letter == '+' ? 62 : letter == '/' ? 63 : -1;
}

void script::py_base64_encode ( const char* data, int32_t size, base::list < char >& out ) {
	const char* digits = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

	for ( int32_t at = 0; at < size; at += 3 ) {
		uint32_t group = static_cast < uint32_t > ( static_cast < uint8_t > ( data [ at ] ) ) << 16;
		int32_t left = size - at;

		if ( left > 1 )
			group |= static_cast < uint32_t > ( static_cast < uint8_t > ( data [ at + 1 ] ) ) << 8;

		if ( left > 2 )
			group |= static_cast < uint8_t > ( data [ at + 2 ] );

		out.push ( digits [ ( group >> 18 ) & 63 ] );
		out.push ( digits [ ( group >> 12 ) & 63 ] );
		out.push ( left > 1 ? digits [ ( group >> 6 ) & 63 ] : '=' );
		out.push ( left > 2 ? digits [ group & 63 ] : '=' );
	}
}

const char* script::py_base64_decode ( const char* data, int32_t size, bool strict, base::list < char >& out, int32_t& counted ) {
	int32_t quad = 0;
	int32_t pads = 0;
	bool padding = false;
	uint32_t carry = 0;

	counted = 0;

	if ( strict && size > 0 && data [ 0 ] == '=' )
		return "Leading padding not allowed";

	for ( int32_t i = 0; i < size; i++ ) {
		char letter = data [ i ];

		if ( letter == '=' ) {
			padding = true;
			pads++;

			if ( quad >= 2 && quad + pads >= 4 ) {
				if ( strict && i + 1 < size )
					return "Excess data after padding";

				return nullptr;
			}

			continue;
		}

		int32_t digit = py_base64_digit ( letter );

		if ( digit < 0 ) {
			if ( strict )
				return "Only base64 data is allowed";

			continue;
		}

		if ( strict && padding )
			return "Discontinuous padding not allowed";

		pads = 0;
		counted++;

		if ( quad == 0 ) {
			carry = static_cast < uint32_t > ( digit );
			quad = 1;
		} else if ( quad == 1 ) {
			out.push ( static_cast < char > ( ( carry << 2 ) | ( static_cast < uint32_t > ( digit ) >> 4 ) ) );
			carry = static_cast < uint32_t > ( digit ) & 0x0F;
			quad = 2;
		} else if ( quad == 2 ) {
			out.push ( static_cast < char > ( ( carry << 4 ) | ( static_cast < uint32_t > ( digit ) >> 2 ) ) );
			carry = static_cast < uint32_t > ( digit ) & 0x03;
			quad = 3;
		} else {
			out.push ( static_cast < char > ( ( carry << 6 ) | static_cast < uint32_t > ( digit ) ) );
			carry = 0;
			quad = 0;
		}
	}

	if ( quad == 1 )
		return "count";

	if ( quad != 0 )
		return "Incorrect padding";

	return nullptr;
}

uint32_t script::py_crc32 ( const char* data, int32_t size, uint32_t start ) {
	uint32_t crc = ~start;

	for ( int32_t i = 0; i < size; i++ ) {
		crc ^= static_cast < uint8_t > ( data [ i ] );

		for ( int32_t bit = 0; bit < 8; bit++ )
			crc = ( crc >> 1 ) ^ ( ( crc & 1u ) ? 0xEDB88320u : 0u );
	}

	return ~crc;
}

uint32_t script::py_crc_hqx ( const char* data, int32_t size, uint32_t start ) {
	uint32_t crc = start & 0xFFFF;

	for ( int32_t i = 0; i < size; i++ ) {
		crc ^= static_cast < uint32_t > ( static_cast < uint8_t > ( data [ i ] ) ) << 8;

		for ( int32_t bit = 0; bit < 8; bit++ )
			crc = ( crc & 0x8000u ) ? ( ( crc << 1 ) ^ 0x1021u ) & 0xFFFF : ( crc << 1 ) & 0xFFFF;
	}

	return crc;
}

uint32_t script::py_adler32 ( const char* data, int32_t size, uint32_t start ) {
	uint32_t low = start & 0xFFFF;
	uint32_t high = start >> 16;

	for ( int32_t i = 0; i < size; i++ ) {
		low = ( low + static_cast < uint8_t > ( data [ i ] ) ) % 65521;
		high = ( high + low ) % 65521;
	}

	return high << 16 | low;
}

bool script::py_binascii_call ( machine& m, py_args& given, value& out ) {
	if ( given.count < 2 || given.items [ 0 ].type != kind::INT )
		return vm_raise ( m, "TypeError", "binascii needs an operation and data" );

	const value& source = given.items [ 1 ];

	if ( source.type != kind::BYTES ) {
		base::writer text;

		text.add ( "a bytes-like object is required, not '" ).add ( type_name_in ( source, style::PYTHON ) ).add ( "'" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	const char* data = source.ref->text.chars;
	int32_t size = source.ref->text.size;
	int64_t operation = given.items [ 0 ].whole;
	uint32_t start = given.count > 2 && given.items [ 2 ].type == kind::INT ? static_cast < uint32_t > ( given.items [ 2 ].whole ) : 0u;
	base::list < char > made;

	switch ( operation ) {
		case 0:
			py_base64_encode ( data, size, made );
			out = make_bytes ( *m.memory, made.data ( ), made.count ( ), true );
			return true;
		case 1: {
			int32_t counted = 0;
			const char* problem = py_base64_decode ( data, size, given.count > 2 && truthy ( given.items [ 2 ] ), made, counted );

			out = make_list ( *m.memory );
			out.ref->frozen = true;
			out.ref->items.push ( make_bool ( problem == nullptr ) );

			if ( problem && base::equal ( problem, "count" ) ) {
				base::writer text;

				text.add ( "Invalid base64-encoded string: number of data characters (" ).number ( counted ).add ( ") cannot be 1 more than a multiple of 4" );
				out.ref->items.push ( make_text ( *m.memory, text.get ( ) ) );
			} else if ( problem ) {
				out.ref->items.push ( make_text ( *m.memory, problem ) );
			} else {
				out.ref->items.push ( make_bytes ( *m.memory, made.data ( ), made.count ( ), true ) );
			}

			return true;
		}
		case 2:
			out = make_int ( py_crc32 ( data, size, start ) );
			return true;
		case 3:
			out = make_int ( py_crc_hqx ( data, size, start ) );
			return true;
		case 4:
			out = make_int ( py_adler32 ( data, size, given.count > 2 && given.items [ 2 ].type == kind::INT ? start : 1u ) );
			return true;
		default:
			return vm_raise ( m, "ValueError", "unknown binascii operation" );
	}
}