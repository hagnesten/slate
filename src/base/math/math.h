#pragma once

#include "base/types/types.h"

namespace base {
	constexpr float pi = 3.14159265358979f;

	template < typename type >
	constexpr type least ( type a, type b ) { return a < b ? a : b; }

	template < typename type >
	constexpr type most ( type a, type b ) { return a > b ? a : b; }

	template < typename type >
	constexpr type clamp ( type value, type low, type high ) { return value < low ? low : value > high ? high : value; }

	constexpr int32_t magnitude ( int32_t value ) { return value < 0 ? -value : value; }

	double error_function ( double value );

	constexpr float mix ( float a, float b, float t ) { return a + ( b - a ) * t; }

	float floor ( float value );

	float ceil ( float value );

	float round ( float value );

	float absolute ( float value );

	float root ( float value );

	float sine ( float turns_in_radians );

	float cosine ( float turns_in_radians );

	float angle_of ( float y, float x );

	float power ( float value, float exponent );

	float exponent ( float value );

	float logarithm ( float value );

	double exponent_wide ( double value );

	double logarithm_wide ( double value );

	double power_wide ( double value, double exponent );

	double power_exact ( double value, double exponent );

	double power_positive ( double value, double exponent );

	void exact_product ( double a, double b, double& high, double& low );

	void wide_multiply ( double& high, double& low, double other_high, double other_low );

	double sine_wide ( double radians );

	double cosine_wide ( double radians );

	double root_wide ( double value );

	double floor_wide ( double value );

	double arc_tangent_wide ( double value );

	double cube_root ( double value );

	double logarithm_plus_one ( double value );

	double exponent_minus_one ( double value );

	bool finite ( float value );
}