#include "script/py_number_methods/py_number_methods.h"
#include "script/py_numbers/py_numbers.h"
#include "script/py_bytes/py_bytes.h"
#include "base/bigint/bigint.h"
#include "base/math/math.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

void script::py_whole_limbs ( const value& one, bool& negative, base::limbs& out ) {
	if ( one.type == kind::BIG ) {
		negative = one.flag;
		out = one.ref->digits;

		return;
	}

	base::big_from_whole ( one.type == kind::BOOL ? ( one.flag ? 1 : 0 ) : one.whole, negative, out );
}

script::value script::py_pair ( machine& m, const value& a, const value& b ) {
	value made = make_list ( *m.memory );

	made.ref->frozen = true;
	made.ref->items.push ( a );
	made.ref->items.push ( b );

	return made;
}

void script::py_float_hex ( double x, base::writer& out ) {
	const char* digits = "0123456789abcdef";

	if ( !py_finite ( x ) ) {
		out.add ( x != x ? "nan" : x < 0.0 ? "-inf" : "inf" );

		return;
	}

	bool negative = x < 0.0 || ( x == 0.0 && 1.0 / x < 0.0 );

	if ( x == 0.0 ) {
		out.add ( negative ? "-0x0.0p+0" : "0x0.0p+0" );

		return;
	}

	int64_t exponent = 0;
	double part = py_frexp ( negative ? -x : x, exponent );
	int64_t shift = 1 - ( -1021 - exponent > 0 ? -1021 - exponent : 0 );

	part = part * py_power_of_two ( shift );
	exponent -= shift;

	if ( negative )
		out.letter ( '-' );

	out.add ( "0x" ).letter ( digits [ static_cast < int32_t > ( part ) ] ).letter ( '.' );
	part -= static_cast < double > ( static_cast < int32_t > ( part ) );

	for ( int32_t i = 0; i < 13; i++ ) {
		part *= 16.0;
		out.letter ( digits [ static_cast < int32_t > ( part ) ] );
		part -= static_cast < double > ( static_cast < int32_t > ( part ) );
	}

	out.letter ( 'p' ).letter ( exponent < 0 ? '-' : '+' ).number ( exponent < 0 ? -exponent : exponent );
}

bool script::py_float_from_hex ( machine& m, const char* text, int32_t size, double& out ) {
	int32_t at = 0;
	int32_t end = size;
	bool negative = false;
	base::writer lowered;

	while ( at < end && ( text [ at ] == ' ' || text [ at ] == '\t' || text [ at ] == '\n' || text [ at ] == '\r' || text [ at ] == '\f' || text [ at ] == '\v' ) )
		at++;

	while ( end > at && ( text [ end - 1 ] == ' ' || text [ end - 1 ] == '\t' || text [ end - 1 ] == '\n' || text [ end - 1 ] == '\r' || text [ end - 1 ] == '\f' || text [ end - 1 ] == '\v' ) )
		end--;

	if ( at < end && ( text [ at ] == '+' || text [ at ] == '-' ) ) {
		negative = text [ at ] == '-';
		at++;
	}

	for ( int32_t i = at; i < end; i++ )
		lowered.letter ( base::lower ( text [ i ] ) );

	const char* rest = lowered.size ( ) ? lowered.get ( ) : "";

	if ( base::equal ( rest, "inf" ) || base::equal ( rest, "infinity" ) || base::equal ( rest, "nan" ) ) {
		double zero = 0.0;

		out = rest [ 0 ] == 'n' ? zero / zero : 1.0e308 * 10.0;
		out = negative ? -out : out;

		return true;
	}

	int32_t place = 0;

	if ( rest [ 0 ] == '0' && rest [ 1 ] == 'x' )
		place = 2;

	base::list < int32_t > nibbles;
	int64_t power = 0;
	bool point = false;
	bool any = false;

	for ( ; rest [ place ]; place++ ) {
		char letter = rest [ place ];
		int32_t nibble = letter >= '0' && letter <= '9' ? letter - '0' : letter >= 'a' && letter <= 'f' ? letter - 'a' + 10 : -1;

		if ( letter == '.' && !point ) {
			point = true;
			continue;
		}

		if ( nibble < 0 )
			break;

		any = true;

		if ( point )
			power -= 4;

		if ( nibble != 0 || !nibbles.empty ( ) )
			nibbles.push ( nibble );
	}

	if ( !any )
		return vm_raise ( m, "ValueError", "invalid hexadecimal floating-point string" );

	if ( rest [ place ] == 'p' ) {
		place++;

		bool down = false;
		int64_t written = 0;
		bool seen = false;

		if ( rest [ place ] == '+' || rest [ place ] == '-' ) {
			down = rest [ place ] == '-';
			place++;
		}

		for ( ; rest [ place ] >= '0' && rest [ place ] <= '9'; place++ ) {
			seen = true;

			if ( written < 1000000000ll )
				written = written * 10 + ( rest [ place ] - '0' );
		}

		if ( !seen )
			return vm_raise ( m, "ValueError", "invalid hexadecimal floating-point string" );

		power += down ? -written : written;
	}

	if ( rest [ place ] )
		return vm_raise ( m, "ValueError", "invalid hexadecimal floating-point string" );

	base::limbs digits;
	int32_t count = nibbles.count ( );

	for ( int32_t i = 0; i < count; i++ ) {
		int32_t from_end = count - 1 - i;

		while ( digits.count ( ) <= from_end / 8 )
			digits.push ( 0u );

		digits [ from_end / 8 ] |= static_cast < uint32_t > ( nibbles [ i ] ) << ( ( from_end % 8 ) * 4 );
	}

	base::big_trim ( digits );
	out = base::big_scaled_real ( digits, false, power );

	if ( !py_finite ( out ) )
		return vm_raise ( m, "OverflowError", "hexadecimal value too large to represent as a float" );

	out = negative ? -out : out;

	return true;
}

void script::py_number_attribute ( const value& owner, const char* name, value& out, bool& found ) {
	bool whole = owner.type == kind::INT || owner.type == kind::BIG || owner.type == kind::BOOL;

	found = false;

	if ( !whole && owner.type != kind::REAL )
		return;

	if ( base::equal ( name, "real" ) ) {
		out = owner.type == kind::BOOL ? make_int ( owner.flag ? 1 : 0 ) : owner;
		found = true;
	} else if ( base::equal ( name, "imag" ) ) {
		out = whole ? make_int ( 0 ) : make_real ( 0.0 );
		found = true;
	} else if ( whole && base::equal ( name, "numerator" ) ) {
		out = owner.type == kind::BOOL ? make_int ( owner.flag ? 1 : 0 ) : owner;
		found = true;
	} else if ( whole && base::equal ( name, "denominator" ) ) {
		out = make_int ( 1 );
		found = true;
	}
}

bool script::py_int_bytes ( machine& m, py which, py_args& given, value& out ) {
	bool making = which == py::NUM_FROM_BYTES;
	int32_t first = making && given.unbound ? 0 : 1;
	value order = given.count > first + 1 ? given.items [ first + 1 ] : py_keyword ( given, "byteorder" );
	value sign = py_keyword ( given, "signed" );
	bool little = false;
	bool wants_sign = !vm_is_missing ( sign ) && truthy ( sign );

	if ( making ) {
		value source = given.count > first ? given.items [ first ] : py_keyword ( given, "bytes" );

		order = given.count > first + 1 ? given.items [ first + 1 ] : py_keyword ( given, "byteorder" );

		if ( !vm_is_missing ( order ) && ( order.type != kind::TEXT || ( !order.ref->text.is ( "little" ) && !order.ref->text.is ( "big" ) ) ) )
			return vm_raise ( m, "ValueError", "byteorder must be either 'little' or 'big'" );

		little = !vm_is_missing ( order ) && order.ref->text.is ( "little" );

		base::list < char > data;

		if ( vm_is_missing ( source ) )
			return vm_raise ( m, "TypeError", "from_bytes() missing required argument 'bytes' (pos 1)" );

		if ( source.type == kind::TEXT )
			return vm_raise ( m, "TypeError", "cannot convert 'str' object to bytes" );

		if ( !py_bytes_fill ( m, source, data ) )
			return false;

		int32_t size = data.count ( );
		base::limbs digits;

		for ( int32_t i = 0; i < size; i++ ) {
			uint8_t byte = static_cast < uint8_t > ( data [ little ? i : size - 1 - i ] );

			while ( digits.count ( ) <= i / 4 )
				digits.push ( 0u );

			digits [ i / 4 ] |= static_cast < uint32_t > ( byte ) << ( ( i % 4 ) * 8 );
		}

		base::big_trim ( digits );

		bool negative = wants_sign && size > 0 && ( static_cast < uint8_t > ( data [ little ? size - 1 : 0 ] ) & 0x80 );

		if ( negative ) {
			base::limbs one;
			base::limbs power;
			base::limbs rest;
			bool ignored = false;

			base::big_from_whole ( 1, ignored, one );
			base::big_shift_left ( one, static_cast < int64_t > ( size ) * 8, power );
			base::big_subtract ( power, digits, rest );
			digits = rest;
		}

		out = make_big ( *m.memory, negative, digits );

		return true;
	}

	value self = given.items [ 0 ];
	value length = given.count > 1 ? given.items [ 1 ] : py_keyword ( given, "length" );
	int64_t size = vm_is_missing ( length ) ? 1 : length.type == kind::INT ? length.whole : -2;

	if ( size == -2 ) {
		base::writer text;

		text.add ( "'" ).add ( type_name_in ( length, style::PYTHON ) ).add ( "' object cannot be interpreted as an integer" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	if ( size < 0 )
		return vm_raise ( m, "ValueError", "length argument must be non-negative" );

	if ( !vm_is_missing ( order ) && ( order.type != kind::TEXT || ( !order.ref->text.is ( "little" ) && !order.ref->text.is ( "big" ) ) ) )
		return vm_raise ( m, "ValueError", "byteorder must be either 'little' or 'big'" );

	little = !vm_is_missing ( order ) && order.ref->text.is ( "little" );

	bool negative = false;
	base::limbs digits;

	py_whole_limbs ( self, negative, digits );
	base::big_trim ( digits );

	if ( negative && !wants_sign )
		return vm_raise ( m, "OverflowError", "can't convert negative int to unsigned" );

	int64_t bits = base::big_bit_length ( digits );
	bool power = bits > 0 && !base::big_any_below ( digits, bits - 1 );
	bool fits = !wants_sign ? bits <= size * 8 : negative ? ( bits <= size * 8 - 1 || ( bits == size * 8 && power ) ) : bits <= size * 8 - 1;

	if ( !fits || size > 1 << 28 )
		return vm_raise ( m, "OverflowError", "int too big to convert" );

	base::list < char > data;

	for ( int64_t i = 0; i < size; i++ ) {
		int64_t limb = i / 4;
		uint32_t word = limb < digits.count ( ) ? digits [ static_cast < int32_t > ( limb ) ] : 0u;

		data.push ( static_cast < char > ( ( word >> ( ( i % 4 ) * 8 ) ) & 0xFF ) );
	}

	if ( negative ) {
		int32_t carry = 1;

		for ( int32_t i = 0; i < data.count ( ); i++ ) {
			int32_t flipped = ( ~static_cast < uint8_t > ( data [ i ] ) & 0xFF ) + carry;

			data [ i ] = static_cast < char > ( flipped & 0xFF );
			carry = flipped >> 8;
		}
	}

	if ( !little ) {
		for ( int32_t i = 0; i < data.count ( ) / 2; i++ ) {
			char swap = data [ i ];

			data [ i ] = data [ data.count ( ) - 1 - i ];
			data [ data.count ( ) - 1 - i ] = swap;
		}
	}

	out = make_bytes ( *m.memory, data.data ( ), data.count ( ), true );

	return true;
}

bool script::py_number_method ( machine& m, py which, py_args& given, value& out ) {
	const char* name = py_names [ static_cast < int32_t > ( which ) ];

	if ( which == py::NUM_TO_BYTES || which == py::NUM_FROM_BYTES )
		return py_int_bytes ( m, which, given, out );

	if ( which == py::NUM_FROMHEX ) {
		int32_t first = given.unbound ? 0 : 1;

		if ( given.count - first != 1 ) {
			base::writer text;

			text.add ( "float.fromhex() takes exactly one argument (" ).number ( given.count - first ).add ( " given)" );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		const value& source = given.items [ first ];

		if ( source.type != kind::TEXT ) {
			base::writer text;

			text.add ( "must be str, not " ).add ( type_name_in ( source, style::PYTHON ) );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		double made = 0.0;

		if ( !py_float_from_hex ( m, source.ref->text.get ( ) ? source.ref->text.get ( ) : "", source.ref->text.size, made ) )
			return false;

		out = make_real ( made );

		return true;
	}

	bool whole = given.count > 0 && given.items [ 0 ].type != kind::REAL;

	if ( given.count != 1 ) {
		base::writer text;

		text.add ( whole ? "int." : "float." ).add ( name ).add ( "() takes no arguments (" ).number ( given.count - 1 ).add ( " given)" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	const value& self = given.items [ 0 ];

	if ( whole ) {
		bool negative = false;
		base::limbs digits;

		py_whole_limbs ( self, negative, digits );

		switch ( which ) {
			case py::NUM_BIT_LENGTH:
				out = make_int ( base::big_bit_length ( digits ) );
				return true;
			case py::NUM_BIT_COUNT: {
				int64_t ones = 0;

				for ( uint32_t limb : digits )
					for ( uint32_t rest = limb; rest; rest &= rest - 1 )
						ones++;

				out = make_int ( ones );
				return true;
			}
			case py::NUM_AS_INTEGER_RATIO:
				out = py_pair ( m, make_big ( *m.memory, negative, digits ), make_int ( 1 ) );
				return true;
			case py::NUM_IS_INTEGER:
				out = make_bool ( true );
				return true;
			case py::NUM_CONJUGATE:
				out = make_big ( *m.memory, negative, digits );
				return true;
			default:
				return vm_fail ( m, "unknown int method" );
		}
	}

	double x = self.real;

	switch ( which ) {
		case py::NUM_AS_INTEGER_RATIO: {
			if ( x != x )
				return vm_raise ( m, "ValueError", "cannot convert NaN to integer ratio" );

			if ( !py_finite ( x ) )
				return vm_raise ( m, "OverflowError", "cannot convert Infinity to integer ratio" );

			int64_t exponent = 0;
			double part = py_frexp ( x < 0.0 ? -x : x, exponent );
			uint64_t mantissa = static_cast < uint64_t > ( part * 9007199254740992.0 );
			bool negative = false;
			base::limbs top;
			base::limbs bottom;
			base::limbs one;

			exponent -= 53;

			while ( mantissa != 0 && ( mantissa & 1ull ) == 0 && exponent < 0 ) {
				mantissa >>= 1;
				exponent++;
			}

			base::big_from_whole ( static_cast < int64_t > ( mantissa ), negative, top );
			base::big_from_whole ( 1, negative, one );

			if ( exponent >= 0 ) {
				base::limbs grown;

				base::big_shift_left ( top, exponent, grown );
				top = grown;
				bottom = one;
			} else {
				base::big_shift_left ( one, -exponent, bottom );
			}

			out = py_pair ( m, make_big ( *m.memory, x < 0.0, top ), make_big ( *m.memory, false, bottom ) );
			return true;
		}
		case py::NUM_IS_INTEGER:
			out = make_bool ( py_finite ( x ) && base::floor_wide ( x ) == x );
			return true;
		case py::NUM_CONJUGATE:
			out = self;
			return true;
		case py::NUM_HEX: {
			base::writer text;

			py_float_hex ( x, text );
			out = make_text ( *m.memory, text.get ( ), text.size ( ) );
			return true;
		}
		default:
			return vm_fail ( m, "unknown float method" );
	}
}