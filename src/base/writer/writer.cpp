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