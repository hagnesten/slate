#pragma once

#include "script/py_builtins/py_builtins.h"

namespace script {
	bool py_math ( machine& m, py which, py_args& given, value& out );

	bool py_math_count ( machine& m, py which, const py_args& given );

	bool py_math_whole ( machine& m, py which, py_args& given, value& out );

	bool py_math_round ( machine& m, py which, py_args& given, value& out );

	bool py_math_many ( machine& m, py which, py_args& given, value& out );

	bool py_math_one ( machine& m, py which, const value& given, value& out );

	bool py_math_two ( machine& m, py which, py_args& given, value& out );

	bool py_math_log ( machine& m, const value& one, double& part, int64_t& twos );

	bool py_whole_arg ( machine& m, const value& one, value& out );

	bool py_real_arg ( machine& m, const value& one, double& out );

	bool py_domain ( machine& m, const char* message, double x, bool shown );

	bool py_finite ( double x );

	double py_frexp ( double x, int64_t& exponent );

	double py_power_of_two ( int64_t exponent );

	double py_fmod ( double x, double y );

	double py_gamma ( double x );

	double py_log_gamma ( double x );

	double py_fsum ( base::list < double >& items );

	double py_erf_series ( double x );

	double py_erfc_fraction ( double x );

	double py_erf ( double x, bool complement );

	double py_scaled_norm ( base::list < double >& items );

	int64_t py_ordered_bits ( double x );

	double py_from_ordered ( int64_t ordered );
}