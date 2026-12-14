#include "base/bigint/bigint.h"

void base::big_trim ( limbs& a ) {
	while ( !a.empty ( ) && a [ a.count ( ) - 1 ] == 0 )
		a.pop ( );
}

void base::big_from_whole ( int64_t whole, bool& negative, limbs& out ) {
	uint64_t size = whole < 0 ? 0ull - static_cast < uint64_t > ( whole ) : static_cast < uint64_t > ( whole );

	negative = whole < 0;
	out.clear ( );

	while ( size != 0 ) {
		out.push ( static_cast < uint32_t > ( size & 0xffffffffull ) );
		size >>= 32;
	}
}

bool base::big_fits_whole ( bool negative, const limbs& a, int64_t& out ) {
	if ( a.count ( ) > 2 )
		return false;

	uint64_t size = 0;

	for ( int32_t i = a.count ( ) - 1; i >= 0; i-- )
		size = ( size << 32 ) | a [ i ];

	if ( !negative && size > 0x7fffffffffffffffull )
		return false;

	if ( negative && size > 0x8000000000000000ull )
		return false;

	out = negative ? static_cast < int64_t > ( 0ull - size ) : static_cast < int64_t > ( size );

	return true;
}

int32_t base::big_compare ( const limbs& a, const limbs& b ) {
	if ( a.count ( ) != b.count ( ) )
		return a.count ( ) < b.count ( ) ? -1 : 1;

	for ( int32_t i = a.count ( ) - 1; i >= 0; i-- )
		if ( a [ i ] != b [ i ] )
			return a [ i ] < b [ i ] ? -1 : 1;

	return 0;
}

void base::big_add ( const limbs& a, const limbs& b, limbs& out ) {
	int32_t size = a.count ( ) > b.count ( ) ? a.count ( ) : b.count ( );
	limbs made;
	uint64_t carry = 0;

	made.resize ( size + 1 );

	for ( int32_t i = 0; i < size; i++ ) {
		uint64_t sum = carry + ( i < a.count ( ) ? a [ i ] : 0u ) + ( i < b.count ( ) ? b [ i ] : 0u );

		made [ i ] = static_cast < uint32_t > ( sum );
		carry = sum >> 32;
	}

	made [ size ] = static_cast < uint32_t > ( carry );
	big_trim ( made );
	out = made;
}

void base::big_subtract ( const limbs& a, const limbs& b, limbs& out ) {
	limbs made;
	int64_t borrow = 0;

	made.resize ( a.count ( ) );

	for ( int32_t i = 0; i < a.count ( ); i++ ) {
		int64_t part = static_cast < int64_t > ( a [ i ] ) - ( i < b.count ( ) ? static_cast < int64_t > ( b [ i ] ) : 0 ) - borrow;

		borrow = part < 0 ? 1 : 0;
		made [ i ] = static_cast < uint32_t > ( part + ( borrow << 32 ) );
	}

	big_trim ( made );
	out = made;
}

void base::big_multiply ( const limbs& a, const limbs& b, limbs& out ) {
	limbs made;

	if ( a.empty ( ) || b.empty ( ) ) {
		out.clear ( );

		return;
	}

	made.resize ( a.count ( ) + b.count ( ) );

	for ( int32_t i = 0; i < a.count ( ); i++ ) {
		uint64_t carry = 0;

		for ( int32_t j = 0; j < b.count ( ); j++ ) {
			uint64_t part = static_cast < uint64_t > ( a [ i ] ) * b [ j ] + made [ i + j ] + carry;

			made [ i + j ] = static_cast < uint32_t > ( part );
			carry = part >> 32;
		}

		made [ i + b.count ( ) ] = static_cast < uint32_t > ( carry );
	}

	big_trim ( made );
	out = made;
}

uint32_t base::big_divide_small ( const limbs& a, uint32_t divisor, limbs& quotient ) {
	limbs made;
	uint64_t rest = 0;

	made.resize ( a.count ( ) );

	for ( int32_t i = a.count ( ) - 1; i >= 0; i-- ) {
		uint64_t part = ( rest << 32 ) | a [ i ];

		made [ i ] = static_cast < uint32_t > ( part / divisor );
		rest = part % divisor;
	}

	big_trim ( made );
	quotient = made;

	return static_cast < uint32_t > ( rest );
}

void base::big_divide ( const limbs& a, const limbs& b, limbs& quotient, limbs& remainder ) {
	if ( big_compare ( a, b ) < 0 ) {
		limbs kept = a;

		quotient.clear ( );
		remainder = kept;

		return;
	}

	if ( b.count ( ) == 1 ) {
		uint32_t rest = big_divide_small ( a, b [ 0 ], quotient );

		remainder.clear ( );

		if ( rest != 0 )
			remainder.push ( rest );

		return;
	}

	int32_t n = b.count ( );
	int32_t m = a.count ( ) - n;
	int32_t shift = __builtin_clz ( b [ n - 1 ] );
	limbs top;
	limbs low;
	limbs made;

	top.resize ( n );
	low.resize ( a.count ( ) + 1 );
	made.resize ( m + 1 );

	for ( int32_t i = n - 1; i > 0; i-- )
		top [ i ] = static_cast < uint32_t > ( ( static_cast < uint64_t > ( b [ i ] ) << shift ) | ( static_cast < uint64_t > ( b [ i - 1 ] ) >> ( 32 - shift ) ) );

	top [ 0 ] = static_cast < uint32_t > ( static_cast < uint64_t > ( b [ 0 ] ) << shift );
	low [ a.count ( ) ] = static_cast < uint32_t > ( static_cast < uint64_t > ( a [ a.count ( ) - 1 ] ) >> ( 32 - shift ) );

	for ( int32_t i = a.count ( ) - 1; i > 0; i-- )
		low [ i ] = static_cast < uint32_t > ( ( static_cast < uint64_t > ( a [ i ] ) << shift ) | ( static_cast < uint64_t > ( a [ i - 1 ] ) >> ( 32 - shift ) ) );

	low [ 0 ] = static_cast < uint32_t > ( static_cast < uint64_t > ( a [ 0 ] ) << shift );

	for ( int32_t j = m; j >= 0; j-- ) {
		uint64_t part = ( static_cast < uint64_t > ( low [ j + n ] ) << 32 ) | low [ j + n - 1 ];
		uint64_t guess = part / top [ n - 1 ];
		uint64_t rest = part % top [ n - 1 ];

		while ( guess >= 0x100000000ull || guess * top [ n - 2 ] > ( ( rest << 32 ) | low [ j + n - 2 ] ) ) {
			guess--;
			rest += top [ n - 1 ];

			if ( rest >= 0x100000000ull )
				break;
		}

		int64_t borrow = 0;
		int64_t step = 0;

		for ( int32_t i = 0; i < n; i++ ) {
			uint64_t product = guess * top [ i ];

			step = static_cast < int64_t > ( low [ i + j ] ) - borrow - static_cast < int64_t > ( product & 0xffffffffull );
			low [ i + j ] = static_cast < uint32_t > ( step );
			borrow = static_cast < int64_t > ( product >> 32 ) - ( step >> 32 );
		}

		step = static_cast < int64_t > ( low [ j + n ] ) - borrow;
		low [ j + n ] = static_cast < uint32_t > ( step );
		made [ j ] = static_cast < uint32_t > ( guess );

		if ( step < 0 ) {
			uint64_t carry = 0;

			made [ j ]--;

			for ( int32_t i = 0; i < n; i++ ) {
				uint64_t sum = static_cast < uint64_t > ( low [ i + j ] ) + top [ i ] + carry;

				low [ i + j ] = static_cast < uint32_t > ( sum );
				carry = sum >> 32;
			}

			low [ j + n ] = static_cast < uint32_t > ( low [ j + n ] + carry );
		}
	}

	limbs rest;

	rest.resize ( n );

	for ( int32_t i = 0; i < n; i++ )
		rest [ i ] = static_cast < uint32_t > ( ( static_cast < uint64_t > ( low [ i ] ) >> shift ) | ( static_cast < uint64_t > ( low [ i + 1 ] ) << ( 32 - shift ) ) );

	big_trim ( made );
	big_trim ( rest );
	quotient = made;
	remainder = rest;
}

void base::big_shift_left ( const limbs& a, int64_t bits, limbs& out ) {
	limbs made;
	int32_t whole = static_cast < int32_t > ( bits / 32 );
	int32_t part = static_cast < int32_t > ( bits % 32 );

	if ( a.empty ( ) ) {
		out.clear ( );

		return;
	}

	made.resize ( a.count ( ) + whole + 1 );

	for ( int32_t i = 0; i < a.count ( ); i++ ) {
		uint64_t moved = static_cast < uint64_t > ( a [ i ] ) << part;

		made [ i + whole ] |= static_cast < uint32_t > ( moved );
		made [ i + whole + 1 ] |= static_cast < uint32_t > ( moved >> 32 );
	}

	big_trim ( made );
	out = made;
}

void base::big_shift_right ( const limbs& a, int64_t bits, limbs& out ) {
	limbs made;
	int64_t whole = bits / 32;
	int32_t part = static_cast < int32_t > ( bits % 32 );

	if ( whole >= a.count ( ) ) {
		out.clear ( );

		return;
	}

	made.resize ( a.count ( ) - static_cast < int32_t > ( whole ) );

	for ( int32_t i = 0; i < made.count ( ); i++ ) {
		uint64_t pair = a [ i + static_cast < int32_t > ( whole ) ];

		if ( i + whole + 1 < a.count ( ) )
			pair |= static_cast < uint64_t > ( a [ i + static_cast < int32_t > ( whole ) + 1 ] ) << 32;

		made [ i ] = static_cast < uint32_t > ( pair >> part );
	}

	big_trim ( made );
	out = made;
}

void base::big_signed_add ( bool a_negative, const limbs& a, bool b_negative, const limbs& b, bool& negative, limbs& out ) {
	if ( a_negative == b_negative ) {
		big_add ( a, b, out );
		negative = a_negative && !out.empty ( );

		return;
	}

	int32_t order = big_compare ( a, b );

	if ( order >= 0 ) {
		big_subtract ( a, b, out );
		negative = a_negative && !out.empty ( );
	} else {
		big_subtract ( b, a, out );
		negative = b_negative;
	}
}

void base::big_twos ( bool negative, const limbs& a, int32_t size, limbs& out ) {
	out.clear ( );
	out.resize ( size );

	for ( int32_t i = 0; i < a.count ( ) && i < size; i++ )
		out [ i ] = a [ i ];

	if ( !negative )
		return;

	uint64_t carry = 1;

	for ( int32_t i = 0; i < size; i++ ) {
		uint64_t sum = static_cast < uint64_t > ( ~out [ i ] ) + carry;

		out [ i ] = static_cast < uint32_t > ( sum );
		carry = sum >> 32;
	}
}

void base::big_from_twos ( const limbs& twos, bool& negative, limbs& out ) {
	negative = !twos.empty ( ) && ( twos [ twos.count ( ) - 1 ] & 0x80000000u ) != 0;
	out = twos;

	if ( negative ) {
		uint64_t carry = 1;

		for ( int32_t i = 0; i < out.count ( ); i++ ) {
			uint64_t sum = static_cast < uint64_t > ( ~out [ i ] ) + carry;

			out [ i ] = static_cast < uint32_t > ( sum );
			carry = sum >> 32;
		}
	}

	big_trim ( out );
}

int64_t base::big_bit_length ( const limbs& a ) {
	if ( a.empty ( ) )
		return 0;

	return static_cast < int64_t > ( a.count ( ) - 1 ) * 32 + ( 32 - __builtin_clz ( a [ a.count ( ) - 1 ] ) );
}

bool base::big_bit ( const limbs& a, int64_t bit ) {
	int64_t at = bit / 32;

	return bit >= 0 && at < a.count ( ) && ( ( a [ static_cast < int32_t > ( at ) ] >> ( bit % 32 ) ) & 1u ) != 0;
}

bool base::big_any_below ( const limbs& a, int64_t bit ) {
	int64_t whole = bit / 32;

	for ( int32_t i = 0; i < whole && i < a.count ( ); i++ )
		if ( a [ i ] != 0 )
			return true;

	if ( whole >= a.count ( ) || bit % 32 == 0 )
		return false;

	return ( a [ static_cast < int32_t > ( whole ) ] & static_cast < uint32_t > ( ( 1ull << ( bit % 32 ) ) - 1ull ) ) != 0;
}

void base::big_power_ten ( int64_t power, limbs& out ) {
	limbs made;
	limbs square;

	made.push ( 1 );
	square.push ( 10 );

	for ( int64_t left = power; left > 0; left >>= 1 ) {
		if ( left & 1 )
			big_multiply ( made, square, made );

		if ( left > 1 )
			big_multiply ( square, square, square );
	}

	out = made;
}

double base::big_scale_two ( double value, int64_t power ) {
	while ( power > 0 && value - value == 0.0 ) {
		int64_t step = power > 60 ? 60 : power;

		value *= static_cast < double > ( 1ull << step );
		power -= step;
	}

	while ( power < 0 && value != 0.0 ) {
		int64_t step = power < -60 ? 60 : -power;

		value /= static_cast < double > ( 1ull << step );
		power += step;
	}

	return value;
}

double base::big_scaled_real ( const limbs& a, bool sticky, int64_t power ) {
	int64_t length = big_bit_length ( a );

	if ( length == 0 )
		return 0.0;

	int64_t top = length + power;

	if ( top > 1024 )
		return 1.0e308 * 10.0;

	int64_t precision = top - 53 < -1074 ? top + 1074 : 53;

	if ( precision <= 0 ) {
		bool above_half = top == -1074 && ( big_any_below ( a, length - 1 ) || sticky );

		return above_half ? big_scale_two ( 1.0, -1074 ) : 0.0;
	}

	int64_t drop = length - precision;
	limbs kept;
	uint64_t mantissa = 0;

	if ( drop > 0 ) {
		big_shift_right ( a, drop, kept );

		for ( int32_t i = kept.count ( ) - 1; i >= 0; i-- )
			mantissa = ( mantissa << 32 ) | kept [ i ];

		bool half = big_bit ( a, drop - 1 );
		bool lower = sticky || big_any_below ( a, drop - 1 );

		if ( half && ( lower || ( mantissa & 1ull ) != 0 ) )
			mantissa++;
	} else {
		for ( int32_t i = a.count ( ) - 1; i >= 0; i-- )
			mantissa = ( mantissa << 32 ) | a [ i ];

		mantissa <<= -drop;
	}

	return big_scale_two ( static_cast < double > ( mantissa ), power + drop );
}

double base::big_to_real ( bool negative, const limbs& a ) {
	double made = big_scaled_real ( a, false, 0 );

	return negative ? -made : made;
}

double base::big_decimal_real ( const char* digits, int32_t count, int64_t exponent ) {
	limbs whole;
	bool negative = false;
	char kept [ 802 ];
	int32_t used = 0;
	bool dropped = false;

	while ( count > 0 && digits [ 0 ] == '0' ) {
		digits++;
		count--;
	}

	while ( count > 0 && digits [ count - 1 ] == '0' ) {
		count--;
		exponent++;
	}

	if ( count == 0 )
		return 0.0;

	if ( count + exponent > 310 )
		return 1.0e308 * 10.0;

	if ( count + exponent < -330 )
		return 0.0;

	for ( int32_t i = 0; i < count; i++ ) {
		if ( used < 800 ) {
			kept [ used++ ] = digits [ i ];
			continue;
		}

		exponent++;
		dropped = dropped || digits [ i ] != '0';
	}

	if ( dropped ) {
		kept [ used++ ] = '1';
		exponent--;
	}

	kept [ used ] = 0;
	big_parse ( kept, 10, negative, whole );

	if ( exponent >= 0 ) {
		limbs scale;

		big_power_ten ( exponent, scale );
		big_multiply ( whole, scale, whole );

		return big_scaled_real ( whole, false, 0 );
	}

	limbs scale;
	limbs quotient;
	limbs remainder;

	big_power_ten ( -exponent, scale );

	int64_t shift = 66 + big_bit_length ( scale ) - big_bit_length ( whole );

	if ( shift < 0 )
		shift = 0;

	big_shift_left ( whole, shift, whole );
	big_divide ( whole, scale, quotient, remainder );

	return big_scaled_real ( quotient, !remainder.empty ( ), -shift );
}

uint64_t base::big_real_digits ( double value, int32_t count, int32_t exponent ) {
	uint64_t bits = __builtin_bit_cast ( uint64_t, value );
	int64_t field = static_cast < int64_t > ( ( bits >> 52 ) & 0x7ffull );
	uint64_t mantissa = bits & 0xfffffffffffffull;
	int64_t two = field == 0 ? -1074 : field - 1075;
	int64_t ten = static_cast < int64_t > ( count ) - 1 - exponent;
	limbs top;
	limbs bottom;
	limbs scale;
	limbs quotient;
	limbs remainder;
	bool negative = false;

	if ( field != 0 )
		mantissa |= 1ull << 52;

	big_from_whole ( static_cast < int64_t > ( mantissa ), negative, top );
	bottom.push ( 1 );

	if ( two > 0 )
		big_shift_left ( top, two, top );
	else
		big_shift_left ( bottom, -two, bottom );

	big_power_ten ( ten < 0 ? -ten : ten, scale );
	big_multiply ( ten >= 0 ? top : bottom, scale, ten >= 0 ? top : bottom );
	big_divide ( top, bottom, quotient, remainder );
	big_shift_left ( remainder, 1, remainder );

	int32_t order = big_compare ( remainder, bottom );
	uint64_t made = 0;

	for ( int32_t i = quotient.count ( ) - 1; i >= 0; i-- )
		made = ( made << 32 ) | quotient [ i ];

	if ( order > 0 || ( order == 0 && ( made & 1ull ) != 0 ) )
		made++;

	return made;
}

bool base::big_from_real ( double real, bool& negative, limbs& out ) {
	if ( real != real || real - real != 0.0 )
		return false;

	uint64_t bits = __builtin_bit_cast ( uint64_t, real );
	int64_t field = static_cast < int64_t > ( ( bits >> 52 ) & 0x7ffull );
	uint64_t mantissa = ( bits & 0xfffffffffffffull ) | ( field != 0 ? 1ull << 52 : 0ull );
	int64_t two = ( field == 0 ? -1074 : field - 1075 );
	limbs made;

	negative = ( bits >> 63 ) != 0;
	made.push ( static_cast < uint32_t > ( mantissa ) );
	made.push ( static_cast < uint32_t > ( mantissa >> 32 ) );
	big_trim ( made );

	if ( two >= 0 )
		big_shift_left ( made, two, made );
	else
		big_shift_right ( made, -two, made );

	out = made;
	negative = negative && !out.empty ( );

	return true;
}

void base::big_write ( bool negative, const limbs& a, writer& out ) {
	if ( a.empty ( ) ) {
		out.letter ( '0' );

		return;
	}

	limbs rest = a;
	list < uint32_t > chunks;

	while ( !rest.empty ( ) )
		chunks.push ( big_divide_small ( rest, 1000000000u, rest ) );

	if ( negative )
		out.letter ( '-' );

	out.number ( static_cast < int64_t > ( chunks [ chunks.count ( ) - 1 ] ) );

	for ( int32_t i = chunks.count ( ) - 2; i >= 0; i-- ) {
		char digits [ 9 ];
		uint32_t chunk = chunks [ i ];

		for ( int32_t k = 8; k >= 0; k-- ) {
			digits [ k ] = static_cast < char > ( '0' + chunk % 10 );
			chunk /= 10;
		}

		out.add ( digits, 9 );
	}
}

bool base::big_parse ( const char* digits, int32_t radix, bool& negative, limbs& out ) {
	limbs made;
	int32_t at = 0;
	int32_t count = 0;

	negative = false;

	while ( digits [ at ] == ' ' || digits [ at ] == '\t' )
		at++;

	if ( digits [ at ] == '-' || digits [ at ] == '+' ) {
		negative = digits [ at ] == '-';
		at++;
	}

	for ( ; digits [ at ]; at++ ) {
		char one = digits [ at ];
		int32_t digit = one >= '0' && one <= '9' ? one - '0' : one >= 'a' && one <= 'z' ? one - 'a' + 10 : one >= 'A' && one <= 'Z' ? one - 'A' + 10 : one == '_' ? -2 : -1;

		if ( digit == -2 && count > 0 )
			continue;

		if ( digit < 0 || digit >= radix )
			break;

		uint64_t carry = static_cast < uint64_t > ( digit );

		for ( int32_t i = 0; i < made.count ( ); i++ ) {
			uint64_t part = static_cast < uint64_t > ( made [ i ] ) * static_cast < uint64_t > ( radix ) + carry;

			made [ i ] = static_cast < uint32_t > ( part );
			carry = part >> 32;
		}

		if ( carry != 0 )
			made.push ( static_cast < uint32_t > ( carry ) );

		count++;
	}

	while ( digits [ at ] == ' ' || digits [ at ] == '\t' || digits [ at ] == '\n' )
		at++;

	if ( count == 0 || digits [ at ] != 0 )
		return false;

	big_trim ( made );
	out = made;
	negative = negative && !out.empty ( );

	return true;
}