#include "base/math/math.h"

float base::floor ( float value ) {
	if ( value >= 2147483000.0f || value <= -2147483000.0f || value != value )
		return value;

	float whole = static_cast < float > ( static_cast < int32_t > ( value ) );

	return whole > value ? whole - 1.0f : whole;
}

float base::ceil ( float value ) {
	return -floor ( -value );
}

float base::round ( float value ) {
	return floor ( value + 0.5f );
}

float base::absolute ( float value ) {
	return value < 0.0f ? -value : value;
}

float base::root ( float value ) {
	return __builtin_sqrtf ( value );
}

float base::sine ( float value ) {
	float turns = value * ( 1.0f / ( 2.0f * pi ) );

	turns -= floor ( turns + 0.5f );

	float x = turns * 2.0f * pi;

	if ( x > pi * 0.5f )
		x = pi - x;
	else if ( x < -pi * 0.5f )
		x = -pi - x;

	float x2 = x * x;

	return x * ( 1.0f + x2 * ( -1.0f / 6.0f + x2 * ( 1.0f / 120.0f + x2 * ( -1.0f / 5040.0f + x2 * ( 1.0f / 362880.0f + x2 * ( -1.0f / 39916800.0f ) ) ) ) ) );
}

float base::cosine ( float value ) {
	return sine ( value + pi * 0.5f );
}

float base::angle_of ( float y, float x ) {
	float wide = absolute ( x );
	float tall = absolute ( y );

	if ( wide == 0.0f && tall == 0.0f )
		return 0.0f;

	float ratio = least ( wide, tall ) / most ( wide, tall );
	float squared = ratio * ratio;
	float angle = ratio * ( 0.9998660f + squared * ( -0.3302995f + squared * ( 0.1801410f + squared * ( -0.0851330f + squared * 0.0208351f ) ) ) );

	if ( tall > wide )
		angle = pi * 0.5f - angle;

	if ( x < 0.0f )
		angle = pi - angle;

	return y < 0.0f ? -angle : angle;
}

float base::logarithm ( float value ) {
	if ( value <= 0.0f )
		return -1.0e30f;

	uint32_t bits = 0;

	__builtin_memcpy ( &bits, &value, 4 );

	int32_t power_of_two = static_cast < int32_t > ( ( bits >> 23 ) & 255 ) - 127;

	bits = ( bits & 0x007FFFFFu ) | 0x3F800000u;

	float mantissa = 1.0f;

	__builtin_memcpy ( &mantissa, &bits, 4 );

	if ( mantissa > 1.41421356f ) {
		mantissa *= 0.5f;
		power_of_two++;
	}

	float y = ( mantissa - 1.0f ) / ( mantissa + 1.0f );
	float y2 = y * y;
	float series = 2.0f * y * ( 1.0f + y2 * ( 1.0f / 3.0f + y2 * ( 1.0f / 5.0f + y2 * ( 1.0f / 7.0f + y2 * ( 1.0f / 9.0f ) ) ) ) );

	return series + static_cast < float > ( power_of_two ) * 0.693147181f;
}

float base::exponent ( float value ) {
	if ( value > 88.0f )
		return 1.0e38f;

	if ( value < -87.0f )
		return 0.0f;

	float scaled = value * 1.44269504f;
	int32_t whole = static_cast < int32_t > ( floor ( scaled + 0.5f ) );
	float rest = value - static_cast < float > ( whole ) * 0.693147181f;
	float series = 1.0f + rest * ( 1.0f + rest * ( 0.5f + rest * ( 1.0f / 6.0f + rest * ( 1.0f / 24.0f + rest * ( 1.0f / 120.0f + rest * ( 1.0f / 720.0f ) ) ) ) ) );
	uint32_t bits = static_cast < uint32_t > ( whole + 127 ) << 23;
	float scale = 1.0f;

	__builtin_memcpy ( &scale, &bits, 4 );

	return series * scale;
}

float base::power ( float value, float exponent_of ) {
	if ( value <= 0.0f )
		return 0.0f;

	return exponent ( logarithm ( value ) * exponent_of );
}

bool base::finite ( float value ) {
	uint32_t bits = 0;

	__builtin_memcpy ( &bits, &value, 4 );

	return ( bits & 0x7F800000u ) != 0x7F800000u;
}