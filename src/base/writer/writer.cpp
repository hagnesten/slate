#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/bigint/bigint.h"
#include "base/memory/memory.h"

base::writer& base::writer::add ( const char* value ) {
	return add ( value, length ( value ) );
}

base::writer& base::writer::add ( const char* value, int32_t count ) {
	if ( !chars.empty ( ) && chars.back ( ) == 0 )
		chars.pop ( );

	for ( int32_t i = 0; value && i < count; i++ )
		chars.push ( value [ i ] );

	return *this;
}

base::writer& base::writer::letter ( char value ) {
	return add ( &value, 1 );
}

base::writer& base::writer::number ( int64_t value ) {
	char digits [ 24 ];
	int32_t n = 0;
	uint64_t rest = value < 0 ? static_cast < uint64_t > ( -( value + 1 ) ) + 1 : static_cast < uint64_t > ( value );

	do {
		digits [ n++ ] = static_cast < char > ( '0' + rest % 10 );
		rest /= 10;
	} while ( rest );

	if ( value < 0 )
		letter ( '-' );

	while ( n > 0 )
		letter ( digits [ --n ] );

	return *this;
}

base::writer& base::writer::padded ( int64_t value, int32_t digits ) {
	int64_t limit = 1;

	for ( int32_t i = 1; i < digits; i++ )
		limit *= 10;

	for ( int64_t at = limit; at > 1 && value < at; at /= 10 )
		letter ( '0' );

	return number ( value );
}

base::writer& base::writer::hex ( uint64_t value, int32_t digits ) {
	const char* marks = "0123456789abcdef";
	int32_t count = digits > 0 ? digits : 1;

	for ( uint64_t rest = value >> ( count * 4 > 60 ? 60 : count * 4 ); digits <= 0 && rest; rest >>= 4 )
		count++;

	for ( int32_t i = count - 1; i >= 0; i-- )
		letter ( marks [ ( value >> ( i * 4 ) ) & 15 ] );

	return *this;
}

base::writer& base::writer::fixed ( double value, int32_t decimals ) {
	if ( value != value )
		return add ( "nan" );

	if ( value < 0.0 ) {
		letter ( '-' );
		value = -value;
	}

	double scale = 1.0;

	for ( int32_t i = 0; i < decimals; i++ )
		scale *= 10.0;

	if ( value > 9.0e17 )
		return add ( "huge" );

	uint64_t whole = static_cast < uint64_t > ( value * scale + 0.5 );
	uint64_t unit = static_cast < uint64_t > ( scale );

	number ( static_cast < int64_t > ( whole / unit ) );

	if ( decimals > 0 ) {
		letter ( '.' );
		padded ( static_cast < int64_t > ( whole % unit ), decimals );
	}

	return *this;
}

void base::write_digits ( writer& out, uint64_t digits, int32_t count, int32_t exponent, bool scientific ) {
	char text [ 24 ];

	for ( int32_t i = count - 1; i >= 0; i-- ) {
		text [ i ] = static_cast < char > ( '0' + digits % 10 );
		digits /= 10;
	}

	while ( count > 1 && text [ count - 1 ] == '0' )
		count--;

	if ( scientific ) {
		out.letter ( text [ 0 ] );

		if ( count > 1 )
			out.letter ( '.' ).add ( text + 1, count - 1 );

		out.letter ( 'e' ).letter ( exponent < 0 ? '-' : '+' );

		if ( exponent > -10 && exponent < 10 )
			out.letter ( '0' );

		out.number ( exponent < 0 ? -exponent : exponent );

		return;
	}

	if ( exponent < 0 ) {
		out.add ( "0." );

		for ( int32_t i = 0; i < -exponent - 1; i++ )
			out.letter ( '0' );

		out.add ( text, count );

		return;
	}

	for ( int32_t i = 0; i <= exponent; i++ )
		out.letter ( i < count ? text [ i ] : '0' );

	out.letter ( '.' );

	if ( count > exponent + 1 )
		out.add ( text + exponent + 1, count - exponent - 1 );
	else
		out.letter ( '0' );
}

void base::write_shortest ( writer& out, double value ) {
	if ( value != value ) {
		out.add ( "nan" );

		return;
	}

	if ( value < 0.0 || ( value == 0.0 && 1.0 / value < 0.0 ) ) {
		out.letter ( '-' );
		value = -value;
	}

	if ( value > 1.7976931348623157e308 ) {
		out.add ( "inf" );

		return;
	}

	if ( value == 0.0 ) {
		out.add ( "0.0" );

		return;
	}

	uint64_t digits = 0;
	int32_t count = 0;
	int32_t exponent = 0;

	shortest_digits ( value, digits, count, exponent );
	write_digits ( out, digits, count, exponent, exponent < -4 || exponent >= 16 );
}

void base::shortest_digits ( double value, uint64_t& digits, int32_t& count, int32_t& exponent ) {
	double scaled = value;

	exponent = 0;

	while ( scaled >= 10.0 ) {
		scaled /= 10.0;
		exponent++;
	}

	while ( scaled < 1.0 ) {
		scaled *= 10.0;
		exponent--;
	}

	digits = 0;
	count = 1;

	uint64_t first = big_real_digits ( value, 17, exponent );

	if ( first >= 100000000000000000ull )
		exponent++;
	else if ( first < 10000000000000000ull )
		exponent--;

	int32_t start = exponent;

	for ( ; count <= 17; count++ ) {
		exponent = start;
		digits = big_real_digits ( value, count, exponent );

		uint64_t top = 1;

		for ( int32_t i = 0; i < count; i++ )
			top *= 10ull;

		if ( digits >= top ) {
			digits /= 10;
			exponent++;
		}

		writer probe;
		double back = 0.0;

		write_digits ( probe, digits, count, exponent, true );

		if ( parse_number ( probe.get ( ), back ) && back == value )
			break;
	}

	if ( count > 17 )
		count = 17;
}

void base::write_number_script ( writer& out, double value ) {
	if ( value != value ) {
		out.add ( "NaN" );

		return;
	}

	if ( value < 0.0 ) {
		out.letter ( '-' );
		value = -value;
	}

	if ( value > 1.7976931348623157e308 ) {
		out.add ( "Infinity" );

		return;
	}

	if ( value == 0.0 ) {
		out.letter ( '0' );

		return;
	}

	uint64_t digits = 0;
	int32_t count = 0;
	int32_t exponent = 0;
	char text [ 24 ];

	shortest_digits ( value, digits, count, exponent );

	for ( int32_t i = count - 1; i >= 0; i-- ) {
		text [ i ] = static_cast < char > ( '0' + digits % 10 );
		digits /= 10;
	}

	while ( count > 1 && text [ count - 1 ] == '0' )
		count--;

	if ( exponent >= 21 || exponent < -6 ) {
		out.letter ( text [ 0 ] );

		if ( count > 1 )
			out.letter ( '.' ).add ( text + 1, count - 1 );

		out.letter ( 'e' ).letter ( exponent < 0 ? '-' : '+' ).number ( exponent < 0 ? -exponent : exponent );

		return;
	}

	if ( exponent < 0 ) {
		out.add ( "0." );

		for ( int32_t i = 0; i < -exponent - 1; i++ )
			out.letter ( '0' );

		out.add ( text, count );

		return;
	}

	for ( int32_t i = 0; i <= exponent; i++ )
		out.letter ( i < count ? text [ i ] : '0' );

	if ( count > exponent + 1 )
		out.letter ( '.' ).add ( text + exponent + 1, count - exponent - 1 );
}

void base::write_quoted ( writer& out, const char* text ) {
	out.letter ( '"' );

	for ( const char* at = text; *at; at++ ) {
		char one = *at;

		if ( one == '"' || one == '\\' )
			out.letter ( '\\' ).letter ( one );
		else if ( one == '\n' )
			out.add ( "\\n" );
		else if ( one == '\t' )
			out.add ( "\\t" );
		else if ( one == '\r' )
			out.add ( "\\r" );
		else
			out.letter ( one );
	}

	out.letter ( '"' );
}

void base::write_quoted_single ( writer& out, const char* text ) {
	bool single = false;
	bool twice = false;

	for ( const char* at = text; at && *at; at++ ) {
		single = single || *at == '\'';
		twice = twice || *at == '"';
	}

	char quote = single && !twice ? '"' : '\'';

	out.letter ( quote );

	for ( const char* at = text; at && *at; at++ ) {
		char one = *at;

		if ( one == quote || one == '\\' )
			out.letter ( '\\' ).letter ( one );
		else if ( one == '\n' )
			out.add ( "\\n" );
		else if ( one == '\t' )
			out.add ( "\\t" );
		else if ( one == '\r' )
			out.add ( "\\r" );
		else
			out.letter ( one );
	}

	out.letter ( quote );
}

void base::write_exact ( writer& out, double value, int32_t& point ) {
	uint64_t bits = 0;

	copy ( &bits, &value, sizeof ( bits ) );

	int32_t raw_exponent = static_cast < int32_t > ( ( bits >> 52 ) & 0x7ff );
	uint64_t mantissa = bits & 0xfffffffffffffull;
	int32_t exponent = 0;

	if ( raw_exponent == 0 ) {
		exponent = -1074;
	} else {
		mantissa |= 1ull << 52;
		exponent = raw_exponent - 1075;
	}

	list < uint32_t > limbs;

	limbs.push ( static_cast < uint32_t > ( mantissa % 1000000000ull ) );
	limbs.push ( static_cast < uint32_t > ( ( mantissa / 1000000000ull ) % 1000000000ull ) );
	limbs.push ( static_cast < uint32_t > ( mantissa / 1000000000000000000ull ) );

	int32_t steps = exponent >= 0 ? exponent : -exponent;
	uint32_t factor = exponent >= 0 ? 2 : 5;

	for ( int32_t s = 0; s < steps; s++ ) {
		uint64_t carry = 0;

		for ( int32_t i = 0; i < limbs.count ( ); i++ ) {
			uint64_t made = static_cast < uint64_t > ( limbs [ i ] ) * factor + carry;

			limbs [ i ] = static_cast < uint32_t > ( made % 1000000000ull );
			carry = made / 1000000000ull;
		}

		if ( carry )
			limbs.push ( static_cast < uint32_t > ( carry ) );
	}

	while ( limbs.count ( ) > 1 && limbs.back ( ) == 0 )
		limbs.pop ( );

	writer digits;

	digits.number ( limbs.back ( ) );

	for ( int32_t i = limbs.count ( ) - 2; i >= 0; i-- )
		digits.padded ( limbs [ i ], 9 );

	int32_t count = digits.size ( );
	int32_t fraction = exponent >= 0 ? 0 : -exponent;

	if ( count <= fraction ) {
		out.letter ( '0' );

		for ( int32_t i = 0; i < fraction - count; i++ )
			out.letter ( '0' );

		out.add ( digits.get ( ), count );
		point = 1;

		return;
	}

	out.add ( digits.get ( ), count );
	point = count - fraction;
}

void base::write_radix ( writer& out, double value, int32_t radix ) {
	const char* marks = "0123456789abcdefghijklmnopqrstuvwxyz";

	if ( value != value ) {
		out.add ( "NaN" );

		return;
	}

	if ( value < 0.0 ) {
		out.letter ( '-' );
		value = -value;
	}

	if ( value > 1.7976931348623157e308 ) {
		out.add ( "Infinity" );

		return;
	}

	double integer = value >= 4503599627370496.0 ? value : static_cast < double > ( static_cast < uint64_t > ( value ) );
	double fraction = value - integer;
	uint64_t bits = 0;
	uint64_t one = 1;
	double next = 0.0;
	double smallest = 0.0;

	copy ( &bits, &value, sizeof ( bits ) );
	bits++;
	copy ( &next, &bits, sizeof ( next ) );
	copy ( &smallest, &one, sizeof ( smallest ) );

	double delta = 0.5 * ( next - value );

	if ( delta < smallest )
		delta = smallest;

	list < char > tail;

	if ( fraction >= delta ) {
		tail.push ( '.' );

		do {
			fraction *= radix;
			delta *= radix;

			int32_t digit = static_cast < int32_t > ( fraction );

			tail.push ( marks [ digit ] );
			fraction -= digit;

			if ( ( fraction > 0.5 || ( fraction == 0.5 && ( digit & 1 ) ) ) && fraction + delta > 1.0 ) {
				for ( ;; ) {
					char last = tail.back ( );

					tail.pop ( );

					if ( last == '.' ) {
						integer += 1.0;

						break;
					}

					int32_t raised = ( last > '9' ? last - 'a' + 10 : last - '0' ) + 1;

					if ( raised < radix ) {
						tail.push ( marks [ raised ] );

						break;
					}
				}

				break;
			}
		} while ( fraction >= delta );
	}

	list < char > head;

	while ( integer / radix >= 9007199254740992.0 ) {
		integer /= radix;
		head.push ( '0' );
	}

	do {
		uint64_t whole = static_cast < uint64_t > ( integer );
		double remainder = static_cast < double > ( whole % static_cast < uint64_t > ( radix ) ) + ( integer - static_cast < double > ( whole ) );

		head.push ( marks [ static_cast < int32_t > ( remainder ) ] );
		integer = ( integer - remainder ) / radix;
	} while ( integer > 0.0 );

	for ( int32_t i = head.count ( ) - 1; i >= 0; i-- )
		out.letter ( head [ i ] );

	if ( tail.count ( ) > 0 )
		out.add ( tail.data ( ), tail.count ( ) );
}

void base::write_fixed_exact ( writer& out, double value, int32_t places, bool even ) {
	if ( value != value ) {
		out.add ( "NaN" );

		return;
	}

	if ( value < 0.0 ) {
		out.letter ( '-' );
		value = -value;
	}

	if ( value > 1.7976931348623157e308 ) {
		out.add ( "Infinity" );

		return;
	}

	writer digits;
	int32_t point = 0;

	write_exact ( digits, value, point );

	const char* text = digits.get ( );
	int32_t count = digits.size ( );
	int32_t keep = point + places;
	list < char > kept;

	for ( int32_t i = 0; i < keep; i++ )
		kept.push ( i < count ? text [ i ] : '0' );

	bool tie = keep < count && text [ keep ] == '5';

	for ( int32_t i = keep + 1; i < count && tie; i++ )
		tie = text [ i ] == '0';

	bool odd = keep > 0 && ( ( kept [ keep - 1 ] - '0' ) % 2 ) == 1;

	if ( keep < count && text [ keep ] >= '5' && !( even && tie && !odd ) ) {
		int32_t i = keep - 1;

		while ( i >= 0 && kept [ i ] == '9' ) {
			kept [ i ] = '0';
			i--;
		}

		if ( i >= 0 ) {
			kept [ i ]++;
		} else {
			kept.insert ( 0, '1' );
			point++;
		}
	}

	int32_t start = 0;

	while ( start < point - 1 && kept [ start ] == '0' )
		start++;

	out.add ( kept.data ( ) + start, point - start );

	if ( places > 0 )
		out.letter ( '.' ).add ( kept.data ( ) + point, places );
}

void base::write_scientific_exact ( writer& out, double value, int32_t places, bool even, char letter ) {
	if ( value < 0.0 ) {
		out.letter ( '-' );
		value = -value;
	}

	writer digits;
	int32_t point = 0;

	write_exact ( digits, value, point );

	const char* text = digits.get ( );
	int32_t count = digits.size ( );
	int32_t first = 0;

	while ( first < count && text [ first ] == '0' )
		first++;

	list < char > kept;
	int32_t exponent = first < count ? point - 1 - first : 0;

	for ( int32_t i = 0; i <= places; i++ )
		kept.push ( first + i < count ? text [ first + i ] : '0' );

	int32_t next = first + places + 1;

	if ( first < count && next < count && text [ next ] >= '5' ) {
		bool tie = text [ next ] == '5';

		for ( int32_t i = next + 1; i < count && tie; i++ )
			tie = text [ i ] == '0';

		bool odd = ( ( kept.back ( ) - '0' ) % 2 ) == 1;

		if ( !( even && tie && !odd ) ) {
			int32_t i = kept.count ( ) - 1;

			while ( i >= 0 && kept [ i ] == '9' ) {
				kept [ i ] = '0';
				i--;
			}

			if ( i >= 0 ) {
				kept [ i ]++;
			} else {
				kept.insert ( 0, '1' );
				kept.pop ( );
				exponent++;
			}
		}
	}

	out.letter ( kept [ 0 ] );

	if ( places > 0 )
		out.letter ( '.' ).add ( kept.data ( ) + 1, places );

	out.letter ( letter ).letter ( exponent < 0 ? '-' : '+' );

	if ( exponent > -10 && exponent < 10 )
		out.letter ( '0' );

	out.number ( exponent < 0 ? -exponent : exponent );
}

double base::round_decimal ( double value, int64_t places, bool even ) {
	if ( value != value || value > 1.7976931348623157e308 || value < -1.7976931348623157e308 )
		return value;

	bool negative = value < 0.0;
	writer digits;
	int32_t point = 0;

	write_exact ( digits, negative ? -value : value, point );

	const char* text = digits.get ( );
	int32_t count = digits.size ( );
	int64_t keep = point + places;

	if ( keep < 0 )
		return negative ? -0.0 : 0.0;

	if ( keep >= count )
		return value;

	list < char > kept;

	for ( int64_t i = 0; i < keep; i++ )
		kept.push ( text [ i ] );

	char next = text [ keep ];
	bool rest = false;

	for ( int64_t i = keep + 1; i < count; i++ )
		rest = rest || text [ i ] != '0';

	bool up = next > '5' || ( next == '5' && rest ) || ( next == '5' && !rest && !even ) || ( next == '5' && !rest && keep > 0 && ( ( kept.back ( ) - '0' ) % 2 == 1 ) );

	if ( up ) {
		int64_t i = keep - 1;

		while ( i >= 0 && kept [ static_cast < int32_t > ( i ) ] == '9' ) {
			kept [ static_cast < int32_t > ( i ) ] = '0';
			i--;
		}

		if ( i >= 0 ) {
			kept [ static_cast < int32_t > ( i ) ]++;
		} else {
			kept.insert ( 0, '1' );
			point++;
		}
	}

	writer made;

	if ( negative )
		made.letter ( '-' );

	if ( kept.empty ( ) )
		made.letter ( '0' );
	else
		made.add ( kept.data ( ), kept.count ( ) );

	made.letter ( 'e' ).number ( static_cast < int64_t > ( point ) - static_cast < int64_t > ( kept.count ( ) ) );

	double back = 0.0;

	parse_number ( made.get ( ), back );

	return back;
}

void base::writer::clear ( ) {
	chars.clear ( );
}

int32_t base::writer::size ( ) const {
	return chars.empty ( ) ? 0 : chars.used - ( chars.items [ chars.used - 1 ] == 0 ? 1 : 0 );
}

const char* base::writer::get ( ) {
	if ( chars.empty ( ) || chars.back ( ) != 0 )
		chars.push ( 0 );

	return chars.data ( );
}

void base::significant_digits ( double value, int32_t keep, writer& out, int32_t& exponent ) {
	writer exact;
	int32_t point = 0;

	write_exact ( exact, value, point );

	const char* text = exact.get ( );
	int32_t count = exact.size ( );
	int32_t first = 0;

	while ( first < count && text [ first ] == '0' )
		first++;

	exponent = 0;

	if ( first == count ) {
		for ( int32_t i = 0; i < keep; i++ )
			out.letter ( '0' );

		return;
	}

	exponent = point - first - 1;

	list < char > kept;

	for ( int32_t i = 0; i < keep; i++ )
		kept.push ( first + i < count ? text [ first + i ] : '0' );

	if ( first + keep < count && text [ first + keep ] >= '5' ) {
		int32_t at = keep - 1;

		while ( at >= 0 && kept [ at ] == '9' ) {
			kept [ at ] = '0';
			at--;
		}

		if ( at >= 0 ) {
			kept [ at ] = static_cast < char > ( kept [ at ] + 1 );
		} else {
			kept.insert ( 0, '1' );
			kept.pop ( );
			exponent++;
		}
	}

	out.add ( kept.data ( ), keep );
}

void base::write_precision ( writer& out, double value, int32_t precision ) {
	if ( value != value ) {
		out.add ( "NaN" );

		return;
	}

	if ( value < 0.0 ) {
		out.letter ( '-' );
		value = -value;
	}

	if ( value > 1.7976931348623157e308 ) {
		out.add ( "Infinity" );

		return;
	}

	writer digits;
	int32_t exponent = 0;

	significant_digits ( value, precision, digits, exponent );

	const char* text = digits.get ( );

	if ( exponent < -6 || exponent >= precision ) {
		out.letter ( text [ 0 ] );

		if ( precision > 1 )
			out.letter ( '.' ).add ( text + 1, precision - 1 );

		out.letter ( 'e' ).letter ( exponent < 0 ? '-' : '+' ).number ( exponent < 0 ? -exponent : exponent );

		return;
	}

	if ( exponent >= 0 ) {
		out.add ( text, exponent + 1 );

		if ( precision > exponent + 1 )
			out.letter ( '.' ).add ( text + exponent + 1, precision - exponent - 1 );

		return;
	}

	out.add ( "0." );

	for ( int32_t i = 0; i < -exponent - 1; i++ )
		out.letter ( '0' );

	out.add ( text, precision );
}

void base::write_exponential ( writer& out, double value, int32_t fraction ) {
	if ( value != value ) {
		out.add ( "NaN" );

		return;
	}

	if ( value < 0.0 ) {
		out.letter ( '-' );
		value = -value;
	}

	if ( value > 1.7976931348623157e308 ) {
		out.add ( "Infinity" );

		return;
	}

	writer digits;
	int32_t exponent = 0;
	int32_t keep = fraction + 1;

	if ( fraction >= 0 ) {
		significant_digits ( value, keep, digits, exponent );
	} else if ( value == 0.0 ) {
		digits.letter ( '0' );
		keep = 1;
	} else {
		uint64_t whole = 0;
		int32_t count = 0;
		char text [ 24 ];

		shortest_digits ( value, whole, count, exponent );

		for ( int32_t i = count - 1; i >= 0; i-- ) {
			text [ i ] = static_cast < char > ( '0' + whole % 10 );
			whole /= 10;
		}

		while ( count > 1 && text [ count - 1 ] == '0' )
			count--;

		digits.add ( text, count );
		keep = count;
	}

	const char* text = digits.get ( );

	out.letter ( text [ 0 ] );

	if ( keep > 1 )
		out.letter ( '.' ).add ( text + 1, keep - 1 );

	out.letter ( 'e' ).letter ( exponent < 0 ? '-' : '+' ).number ( exponent < 0 ? -exponent : exponent );
}