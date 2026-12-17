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

double base::exponent_wide ( double value ) {
	uint64_t bits = 0x7FF0000000000000ull;
	double result = 0.0;

	if ( value > 709.0 ) {
		__builtin_memcpy ( &result, &bits, 8 );

		return result;
	}

	if ( value < -708.0 )
		return 0.0;

	double scaled = value * 1.4426950408889634;
	int64_t whole = static_cast < int64_t > ( scaled < 0.0 ? scaled - 0.5 : scaled + 0.5 );
	double rest = value - static_cast < double > ( whole ) * 6.93147180369123816490e-01 - static_cast < double > ( whole ) * 1.90821492927058770002e-10;
	double term = 1.0;
	double sum = 1.0;

	for ( int32_t i = 1; i < 18; i++ ) {
		term *= rest / static_cast < double > ( i );
		sum += term;
	}

	bits = static_cast < uint64_t > ( whole + 1023 ) << 52;
	__builtin_memcpy ( &result, &bits, 8 );

	return sum * result;
}

double base::logarithm_wide ( double value ) {
	if ( value <= 0.0 )
		return -1.0e300;

	uint64_t bits = 0;
	int64_t power_of_two = 0;

	__builtin_memcpy ( &bits, &value, 8 );

	if ( !( ( bits >> 52 ) & 2047 ) ) {
		value *= 18014398509481984.0;
		power_of_two = -54;
		__builtin_memcpy ( &bits, &value, 8 );
	}

	power_of_two += static_cast < int64_t > ( ( bits >> 52 ) & 2047 ) - 1023;
	bits = ( bits & 0x000FFFFFFFFFFFFFull ) | 0x3FF0000000000000ull;

	double mantissa = 1.0;

	__builtin_memcpy ( &mantissa, &bits, 8 );

	if ( mantissa > 1.4142135623730951 ) {
		mantissa *= 0.5;
		power_of_two++;
	}

	double y = ( mantissa - 1.0 ) / ( mantissa + 1.0 );
	double y2 = y * y;
	double series = 0.0;

	for ( int32_t k = 14; k >= 0; k-- )
		series = series * y2 + 1.0 / static_cast < double > ( 2 * k + 1 );

	double whole = static_cast < double > ( power_of_two );

	return whole * 6.93147180369123816490e-01 + ( 2.0 * y * series + whole * 1.90821492927058770002e-10 );
}

double base::power_wide ( double value, double exponent_of ) {
	if ( value <= 0.0 )
		return 0.0;

	return exponent_wide ( logarithm_wide ( value ) * exponent_of );
}

void base::exact_product ( double a, double b, double& high, double& low ) {
	double split_a = 134217729.0 * a;
	double a_high = split_a - ( split_a - a );
	double a_low = a - a_high;
	double split_b = 134217729.0 * b;
	double b_high = split_b - ( split_b - b );
	double b_low = b - b_high;

	high = a * b;

	if ( high - high != 0.0 || high == 0.0 || split_a - split_a != 0.0 || split_b - split_b != 0.0 ) {
		low = 0.0;

		return;
	}

	low = ( ( a_high * b_high - high ) + a_high * b_low + a_low * b_high ) + a_low * b_low;
}

void base::wide_multiply ( double& high, double& low, double other_high, double other_low ) {
	double product_high = 0.0;
	double product_low = 0.0;

	exact_product ( high, other_high, product_high, product_low );

	if ( product_high - product_high != 0.0 || product_high == 0.0 ) {
		high = product_high;
		low = 0.0;

		return;
	}

	product_low += high * other_low + low * other_high;
	high = product_high + product_low;
	low = product_low - ( high - product_high );
}

double base::power_positive ( double value, double exponent_of ) {
	if ( exponent_of == 0.5 )
		return root_wide ( value );

	if ( floor_wide ( exponent_of ) != exponent_of || exponent_of <= -1.0e18 || exponent_of >= 1.0e18 )
		return exponent_wide ( logarithm_wide ( value ) * exponent_of );

	int64_t left = static_cast < int64_t > ( exponent_of < 0.0 ? -exponent_of : exponent_of );
	double high = 1.0;
	double low = 0.0;
	double square_high = value;
	double square_low = 0.0;

	for ( ; left > 0; left >>= 1 ) {
		if ( left & 1 )
			wide_multiply ( high, low, square_high, square_low );

		if ( left > 1 )
			wide_multiply ( square_high, square_low, square_high, square_low );
	}

	if ( exponent_of > 0.0 )
		return high + low;

	if ( high - high != 0.0 )
		return 0.0;

	if ( high == 0.0 )
		return 1.0e308 * 10.0;

	double inverse = 1.0 / high;
	double product_high = 0.0;
	double product_low = 0.0;

	exact_product ( inverse, high, product_high, product_low );

	double rest = ( ( 1.0 - product_high ) - product_low ) - inverse * low;

	return inverse + inverse * rest;
}

double base::power_exact ( double value, double exponent_of ) {
	const double largest = 1.7976931348623157e308;

	if ( exponent_of == 0.0 || value == 1.0 )
		return 1.0;

	if ( value != value || exponent_of != exponent_of )
		return value + exponent_of;

	double size = value < 0.0 ? -value : value;
	double reach = exponent_of < 0.0 ? -exponent_of : exponent_of;

	if ( reach > largest ) {
		if ( size == 1.0 )
			return 1.0;

		return ( size > 1.0 ) == ( exponent_of > 0.0 ) ? reach : 0.0;
	}

	bool whole = floor_wide ( exponent_of ) == exponent_of;
	bool odd = whole && reach < 9007199254740992.0 && ( static_cast < int64_t > ( reach ) & 1 );

	if ( size > largest ) {
		if ( exponent_of > 0.0 )
			return value < 0.0 && odd ? value : size;

		return value < 0.0 && odd ? -0.0 : 0.0;
	}

	if ( value == 0.0 ) {
		if ( exponent_of > 0.0 )
			return odd ? value : 0.0;

		return odd ? 1.0 / value : 1.0 / size;
	}

	if ( value < 0.0 && !whole ) {
		double zero = 0.0;

		return zero / zero;
	}

	double made = power_positive ( size, exponent_of );

	return value < 0.0 && odd ? -made : made;
}

double base::sine_wide ( double radians ) {
	double turns = radians * 0.15915494309189535;
	double whole = static_cast < double > ( static_cast < int64_t > ( turns < 0.0 ? turns - 0.5 : turns + 0.5 ) );
	double x = ( radians - whole * 6.28125 ) - whole * 1.9353071795864769e-3;
	double half = 1.5707963267948966;

	if ( x > half )
		x = 3.141592653589793 - x;
	else if ( x < -half )
		x = -3.141592653589793 - x;

	double x2 = x * x;
	double term = x;
	double sum = x;

	for ( int32_t i = 1; i < 14; i++ ) {
		term *= -x2 / static_cast < double > ( ( 2 * i ) * ( 2 * i + 1 ) );
		sum += term;
	}

	return sum;
}

double base::cosine_wide ( double radians ) {
	return sine_wide ( radians + 1.5707963267948966 );
}

double base::root_wide ( double value ) {
	return __builtin_sqrt ( value );
}

double base::floor_wide ( double value ) {
	if ( value >= 9007199254740992.0 || value <= -9007199254740992.0 || value != value )
		return value;

	double whole = static_cast < double > ( static_cast < int64_t > ( value ) );

	return whole > value ? whole - 1.0 : whole;
}

double base::arc_tangent_wide ( double value ) {
	if ( value != value )
		return value;

	if ( value < 0.0 )
		return -arc_tangent_wide ( -value );

	if ( value > 1.0 )
		return 1.5707963267948966 - arc_tangent_wide ( 1.0 / value );

	double offset = 0.0;

	if ( value > 0.2679491924311227 ) {
		value = ( value * 1.7320508075688772 - 1.0 ) / ( value + 1.7320508075688772 );
		offset = 0.5235987755982988;
	}

	double square = value * value;
	double term = value;
	double sum = 0.0;

	for ( int32_t n = 0; n < 30; n++ ) {
		sum += term / static_cast < double > ( 2 * n + 1 );
		term *= -square;
	}

	return offset + sum;
}

bool base::finite ( float value ) {
	uint32_t bits = 0;

	__builtin_memcpy ( &bits, &value, 4 );

	return ( bits & 0x7F800000u ) != 0x7F800000u;
}

double base::error_function ( double value ) {
	double z = value < 0.0 ? -value : value;
	double t = 1.0 / ( 1.0 + 0.5 * z );
	double poly = -1.26551223 + t * ( 1.00002368 + t * ( 0.37409196 + t * ( 0.09678418 + t * ( -0.18628806 + t * ( 0.27886807 + t * ( -1.13520398 + t * ( 1.48851587 + t * ( -0.82215223 + t * 0.17087277 ) ) ) ) ) ) ) );
	double complement = t * exponent_wide ( -z * z + poly );

	return value >= 0.0 ? 1.0 - complement : complement - 1.0;
}

double base::cube_root ( double value ) {
	if ( value != value || value == 0.0 || value > 1.7976931348623157e308 || value < -1.7976931348623157e308 )
		return value;

	double size = value < 0.0 ? -value : value;
	double guess = exponent_wide ( logarithm_wide ( size ) / 3.0 );

	for ( int32_t i = 0; i < 4; i++ )
		guess = guess - ( guess * guess * guess - size ) / ( 3.0 * guess * guess );

	return value < 0.0 ? -guess : guess;
}

double base::logarithm_plus_one ( double value ) {
	double zero = 0.0;

	if ( value != value || value < -1.0 )
		return zero / zero;

	if ( value == -1.0 )
		return -1.0e308 * 10.0;

	if ( value > 1.7976931348623157e308 )
		return value;

	if ( value > -1.0e-4 && value < 1.0e-4 )
		return value - value * value * ( 0.5 - value * ( 1.0 / 3.0 - value * ( 0.25 - value * 0.2 ) ) );

	double sum = 1.0 + value;

	return logarithm_wide ( sum ) * value / ( sum - 1.0 );
}

double base::exponent_minus_one ( double value ) {
	if ( value != value || value == 0.0 )
		return value;

	if ( value > 709.0 )
		return exponent_wide ( value );

	if ( value > -1.0e-4 && value < 1.0e-4 )
		return value + value * value * ( 0.5 + value * ( 1.0 / 6.0 + value * ( 1.0 / 24.0 + value / 120.0 ) ) );

	double raised = exponent_wide ( value );

	if ( raised == 1.0 )
		return value;

	if ( raised - 1.0 == -1.0 )
		return -1.0;

	return ( raised - 1.0 ) * value / logarithm_wide ( raised );
}