#include "base/writer/writer.h"
#include "base/strings/strings.h"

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

	int32_t exponent = 0;
	double scaled = value;

	while ( scaled >= 10.0 ) {
		scaled /= 10.0;
		exponent++;
	}

	while ( scaled < 1.0 ) {
		scaled *= 10.0;
		exponent--;
	}

	uint64_t digits = 0;
	int32_t count = 1;

	for ( ; count <= 17; count++ ) {
		double shift = 1.0;
		int32_t places = count - 1 - exponent;

		for ( int32_t i = 0; i < ( places < 0 ? -places : places ); i++ )
			shift *= 10.0;

		double exact = places >= 0 ? value * shift : value / shift;

		digits = static_cast < uint64_t > ( exact + 0.5 );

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

	write_digits ( out, digits, count, exponent, exponent < -4 || exponent >= 16 );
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