#include "media/sound/opus_silk_math/opus_silk_math.h"

int32_t media::silk_wrap ( int64_t value ) {
	return static_cast < int32_t > ( static_cast < uint32_t > ( static_cast < uint64_t > ( value ) ) );
}

int32_t media::silk_shift_left ( int32_t value, int32_t shift ) {
	return static_cast < int32_t > ( static_cast < uint32_t > ( value ) << shift );
}

int32_t media::silk_mul_wb ( int32_t a, int32_t b ) {
	return silk_wrap ( ( static_cast < int64_t > ( a ) * static_cast < int16_t > ( b ) ) >> 16 );
}

int32_t media::silk_mla_wb ( int32_t a, int32_t b, int32_t c ) {
	return silk_wrap ( a + ( ( static_cast < int64_t > ( b ) * static_cast < int16_t > ( c ) ) >> 16 ) );
}

int32_t media::silk_mul_ww ( int32_t a, int32_t b ) {
	return silk_wrap ( ( static_cast < int64_t > ( a ) * b ) >> 16 );
}

int32_t media::silk_mla_ww ( int32_t a, int32_t b, int32_t c ) {
	return silk_wrap ( a + ( ( static_cast < int64_t > ( b ) * c ) >> 16 ) );
}

int32_t media::silk_mul_bb ( int32_t a, int32_t b ) {
	return static_cast < int32_t > ( static_cast < int16_t > ( a ) ) * static_cast < int32_t > ( static_cast < int16_t > ( b ) );
}

int32_t media::silk_mla_bb ( int32_t a, int32_t b, int32_t c ) {
	return silk_wrap ( static_cast < int64_t > ( a ) + silk_mul_bb ( b, c ) );
}

int32_t media::silk_mul_high ( int32_t a, int32_t b ) {
	return static_cast < int32_t > ( ( static_cast < int64_t > ( a ) * b ) >> 32 );
}

int32_t media::silk_round_shift ( int32_t value, int32_t shift ) {
	if ( shift == 1 )
		return ( value >> 1 ) + ( value & 1 );

	return ( ( value >> ( shift - 1 ) ) + 1 ) >> 1;
}

int64_t media::silk_round_shift_wide ( int64_t value, int32_t shift ) {
	if ( shift == 1 )
		return ( value >> 1 ) + ( value & 1 );

	return ( ( value >> ( shift - 1 ) ) + 1 ) >> 1;
}

int32_t media::silk_saturate16 ( int32_t value ) {
	return value > 32767 ? 32767 : value < -32768 ? -32768 : value;
}

int32_t media::silk_add_saturate ( int32_t a, int32_t b ) {
	int64_t sum = static_cast < int64_t > ( a ) + b;

	return sum > 2147483647 ? 2147483647 : sum < -2147483647 - 1 ? -2147483647 - 1 : static_cast < int32_t > ( sum );
}

int32_t media::silk_subtract_saturate ( int32_t a, int32_t b ) {
	int64_t difference = static_cast < int64_t > ( a ) - b;

	return difference > 2147483647 ? 2147483647 : difference < -2147483647 - 1 ? -2147483647 - 1 : static_cast < int32_t > ( difference );
}

int32_t media::silk_limit ( int32_t value, int32_t first, int32_t second ) {
	if ( first > second )
		return value > first ? first : value < second ? second : value;

	return value > second ? second : value < first ? first : value;
}

int32_t media::silk_shift_left_saturate ( int32_t value, int32_t shift ) {
	int32_t low = ( -2147483647 - 1 ) >> shift;
	int32_t high = 2147483647 >> shift;

	return silk_shift_left ( silk_limit ( value, low, high ), shift );
}

int32_t media::silk_leading_zeros ( int32_t value ) {
	uint32_t bits = static_cast < uint32_t > ( value );
	int32_t count = 0;

	if ( bits == 0 )
		return 32;

	while ( !( bits & 0x80000000u ) ) {
		bits <<= 1;
		count++;
	}

	return count;
}

int32_t media::silk_inverse ( int32_t b, int32_t q ) {
	int32_t magnitude = b < 0 ? -b : b;
	int32_t headroom = silk_leading_zeros ( magnitude ) - 1;
	int32_t normalized = silk_shift_left ( b, headroom );
	int32_t inverse = ( 2147483647 >> 2 ) / static_cast < int16_t > ( normalized >> 16 );
	int32_t result = silk_shift_left ( inverse, 16 );
	int32_t error = silk_shift_left ( ( 1 << 29 ) - silk_mul_wb ( normalized, inverse ), 3 );

	result = silk_mla_ww ( result, error, inverse );

	int32_t shift = 61 - headroom - q;

	if ( shift <= 0 )
		return silk_shift_left_saturate ( result, -shift );

	return shift < 32 ? result >> shift : 0;
}

int32_t media::silk_divide ( int32_t a, int32_t b, int32_t q ) {
	int32_t a_headroom = silk_leading_zeros ( a < 0 ? -a : a ) - 1;
	int32_t a_normalized = silk_shift_left ( a, a_headroom );
	int32_t b_headroom = silk_leading_zeros ( b < 0 ? -b : b ) - 1;
	int32_t b_normalized = silk_shift_left ( b, b_headroom );
	int32_t inverse = ( 2147483647 >> 2 ) / static_cast < int16_t > ( b_normalized >> 16 );
	int32_t result = silk_mul_wb ( a_normalized, inverse );

	a_normalized = silk_wrap ( static_cast < int64_t > ( a_normalized ) - silk_shift_left ( silk_mul_high ( b_normalized, result ), 3 ) );
	result = silk_mla_wb ( result, a_normalized, inverse );

	int32_t shift = 29 + a_headroom - b_headroom - q;

	if ( shift < 0 )
		return silk_shift_left_saturate ( result, -shift );

	return shift < 32 ? result >> shift : 0;
}

int32_t media::silk_log_to_linear ( int32_t log_q7 ) {
	if ( log_q7 < 0 )
		return 0;

	if ( log_q7 >= 3967 )
		return 2147483647;

	int32_t out = 1 << ( log_q7 >> 7 );
	int32_t fraction = log_q7 & 0x7F;
	int32_t shape = silk_mla_wb ( fraction, silk_mul_bb ( fraction, 128 - fraction ), -174 );

	if ( log_q7 < 2048 )
		return out + ( ( out * shape ) >> 7 );

	return out + ( out >> 7 ) * shape;
}

int32_t media::silk_random ( int32_t seed ) {
	return static_cast < int32_t > ( 907633515u + static_cast < uint32_t > ( seed ) * 196314165u );
}