#include "script/py_numbers/py_numbers.h"
#include "script/py_class/py_class.h"
#include "script/py_bigint/py_bigint.h"
#include "script/builtins/builtins.h"
#include "base/math/math.h"
#include "base/bigint/bigint.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool script::py_finite ( double x ) {
	return x == x && x <= 1.7976931348623157e308 && x >= -1.7976931348623157e308;
}

bool script::py_whole_arg ( machine& m, const value& one, value& out ) {
	if ( one.type == kind::BOOL ) {
		out = make_int ( one.flag ? 1 : 0 );

		return true;
	}

	if ( one.type == kind::INT || one.type == kind::BIG ) {
		out = one;

		return true;
	}

	if ( one.type == kind::INSTANCE ) {
		bool found = false;

		if ( !py_dunder ( m, one, "__index__", nullptr, 0, out, found ) )
			return false;

		if ( found && ( out.type == kind::INT || out.type == kind::BIG ) )
			return true;
	}

	base::writer text;

	text.add ( "'" ).add ( type_name_in ( one, style::PYTHON ) ).add ( "' object cannot be interpreted as an integer" );

	return vm_raise ( m, "TypeError", text.get ( ) );
}

bool script::py_real_arg ( machine& m, const value& one, double& out ) {
	if ( one.type == kind::INT || one.type == kind::REAL || one.type == kind::BOOL ) {
		out = as_real ( one );

		return true;
	}

	if ( one.type == kind::BIG )
		return py_big_real ( m, one, out );

	if ( one.type == kind::INSTANCE ) {
		value made;
		bool found = false;

		if ( !py_dunder ( m, one, "__float__", nullptr, 0, made, found ) )
			return false;

		if ( !found && !py_dunder ( m, one, "__index__", nullptr, 0, made, found ) )
			return false;

		if ( found && ( made.type == kind::REAL || made.type == kind::INT || made.type == kind::BIG ) )
			return py_big_real ( m, made, out );
	}

	base::writer text;

	text.add ( "must be real number, not " ).add ( type_name_in ( one, style::PYTHON ) );

	return vm_raise ( m, "TypeError", text.get ( ) );
}

bool script::py_domain ( machine& m, const char* message, double x, bool shown ) {
	base::writer text;

	text.add ( message );

	if ( shown ) {
		text.add ( ", got " );
		base::write_shortest ( text, x );
	}

	return vm_raise ( m, "ValueError", text.get ( ) );
}

double script::py_frexp ( double x, int64_t& exponent ) {
	exponent = 0;

	if ( x == 0.0 || !py_finite ( x ) )
		return x;

	uint64_t bits = 0;

	__builtin_memcpy ( &bits, &x, 8 );

	int64_t stored = static_cast < int64_t > ( ( bits >> 52 ) & 2047 );

	if ( stored == 0 ) {
		x *= 18446744073709551616.0;
		__builtin_memcpy ( &bits, &x, 8 );
		stored = static_cast < int64_t > ( ( bits >> 52 ) & 2047 );
		exponent = -64;
	}

	exponent += stored - 1022;
	bits = ( bits & 0x800FFFFFFFFFFFFFull ) | ( 1022ull << 52 );
	__builtin_memcpy ( &x, &bits, 8 );

	return x;
}

double script::py_power_of_two ( int64_t exponent ) {
	uint64_t bits = static_cast < uint64_t > ( exponent + 1023 ) << 52;
	double made = 0.0;

	__builtin_memcpy ( &made, &bits, 8 );

	return made;
}

double script::py_fmod ( double x, double y ) {
	double a = x < 0.0 ? -x : x;
	double b = y < 0.0 ? -y : y;

	if ( a < b )
		return x;

	double scaled = b;

	while ( scaled * 2.0 <= a && scaled * 2.0 < 1.7976931348623157e308 )
		scaled *= 2.0;

	while ( scaled >= b ) {
		if ( a >= scaled )
			a -= scaled;

		scaled /= 2.0;
	}

	return x < 0.0 ? -a : a;
}

double script::py_gamma ( double x ) {
	const double weights [ 9 ] = { 0.99999999999980993, 676.5203681218851, -1259.1392167224028, 771.32342877765313, -176.61502916214059, 12.507343278686905, -0.13857109526572012, 9.9843695780195716e-6, 1.5056327351493116e-7 };
	const double half_turn = 3.141592653589793;

	if ( x == base::floor_wide ( x ) && x >= 1.0 && x <= 172.0 ) {
		double high = 1.0;
		double low = 0.0;

		for ( double i = 2.0; i < x; i += 1.0 )
			base::wide_multiply ( high, low, i, 0.0 );

		return high + low;
	}

	if ( x < 0.5 )
		return half_turn / ( base::sine_wide ( half_turn * x ) * py_gamma ( 1.0 - x ) );

	if ( x > 172.0 )
		return 1.0e308 * 10.0;

	double z = x - 1.0;
	double sum = weights [ 0 ];

	for ( int32_t i = 1; i < 9; i++ )
		sum += weights [ i ] / ( z + i );

	double t = z + 7.5;
	double half = base::power_wide ( t, ( z + 0.5 ) / 2.0 );

	return base::root_wide ( 2.0 * half_turn ) * half * ( half * base::exponent_wide ( -t ) ) * sum;
}

double script::py_log_gamma ( double x ) {
	const double weights [ 9 ] = { 0.99999999999980993, 676.5203681218851, -1259.1392167224028, 771.32342877765313, -176.61502916214059, 12.507343278686905, -0.13857109526572012, 9.9843695780195716e-6, 1.5056327351493116e-7 };
	const double half_turn = 3.141592653589793;

	if ( x == 1.0 || x == 2.0 )
		return 0.0;

	if ( x < 0.5 ) {
		double s = base::sine_wide ( half_turn * x );

		return base::logarithm_wide ( half_turn / ( s < 0.0 ? -s : s ) ) - py_log_gamma ( 1.0 - x );
	}

	double z = x - 1.0;
	double sum = weights [ 0 ];

	for ( int32_t i = 1; i < 9; i++ )
		sum += weights [ i ] / ( z + i );

	double t = z + 7.5;

	return 0.5 * base::logarithm_wide ( 2.0 * half_turn ) + ( z + 0.5 ) * base::logarithm_wide ( t ) - t + base::logarithm_wide ( sum );
}

double script::py_fsum ( base::list < double >& items ) {
	base::list < double > partials;

	for ( double x : items ) {
		int32_t kept = 0;

		for ( int32_t k = 0; k < partials.count ( ); k++ ) {
			double y = partials [ k ];

			if ( ( x < 0.0 ? -x : x ) < ( y < 0.0 ? -y : y ) ) {
				double swap = x;

				x = y;
				y = swap;
			}

			double high = x + y;
			double low = y - ( high - x );

			if ( low != 0.0 )
				partials [ kept++ ] = low;

			x = high;
		}

		while ( partials.count ( ) > kept )
			partials.pop ( );

		partials.push ( x );
	}

	if ( partials.empty ( ) )
		return 0.0;

	int32_t at = partials.count ( ) - 1;
	double high = partials [ at ];
	double low = 0.0;

	while ( at > 0 ) {
		double x = high;
		double y = partials [ --at ];

		high = x + y;
		low = y - ( high - x );

		if ( low != 0.0 )
			break;
	}

	if ( at > 0 && ( ( low < 0.0 && partials [ at - 1 ] < 0.0 ) || ( low > 0.0 && partials [ at - 1 ] > 0.0 ) ) ) {
		double y = low * 2.0;
		double x = high + y;

		if ( y == x - high )
			high = x;
	}

	return high;
}

double script::py_erf_series ( double x ) {
	double square = x * x;
	double sum = 0.0;
	double half_odd = 25.5;

	for ( int32_t i = 0; i < 25; i++ ) {
		sum = 2.0 + square * sum / half_odd;
		half_odd -= 1.0;
	}

	return sum * x * base::exponent_wide ( -square ) / 1.7724538509055160;
}

double script::py_erfc_fraction ( double x ) {
	if ( x >= 30.0 )
		return 0.0;

	double square = x * x;
	double top = 1.0;
	double top_before = 0.0;
	double step = 0.5;
	double bottom = step + square;
	double bottom_before = 1.0;
	double part = 0.0;

	for ( int32_t i = 0; i < 50; i++ ) {
		part += step;
		step += 2.0;

		double factor = step + square;
		double kept = top;

		top = factor * top - part * top_before;
		top_before = kept;
		kept = bottom;
		bottom = factor * bottom - part * bottom_before;
		bottom_before = kept;
	}

	return top / bottom * x * base::exponent_wide ( -square ) / 1.7724538509055160;
}

double script::py_erf ( double x, bool complement ) {
	if ( x != x )
		return x;

	double size = x < 0.0 ? -x : x;

	if ( size < 1.5 )
		return complement ? 1.0 - py_erf_series ( x ) : py_erf_series ( x );

	double tail = py_erfc_fraction ( size );

	if ( complement )
		return x > 0.0 ? tail : 2.0 - tail;

	return x > 0.0 ? 1.0 - tail : tail - 1.0;
}

double script::py_scaled_norm ( base::list < double >& items ) {
	double largest = 0.0;
	bool lost = false;

	for ( double x : items ) {
		double size = x < 0.0 ? -x : x;

		if ( size > 1.7976931348623157e308 )
			return size;

		if ( x != x )
			lost = true;
		else if ( size > largest )
			largest = size;
	}

	if ( lost ) {
		double zero = 0.0;

		return zero / zero;
	}

	if ( largest == 0.0 )
		return 0.0;

	base::list < double > squares;

	for ( double x : items )
		squares.push ( ( x / largest ) * ( x / largest ) );

	return largest * base::root_wide ( py_fsum ( squares ) );
}

int64_t script::py_ordered_bits ( double x ) {
	uint64_t bits = 0;

	__builtin_memcpy ( &bits, &x, 8 );

	if ( bits >> 63 )
		return -static_cast < int64_t > ( bits & 0x7FFFFFFFFFFFFFFFull );

	return static_cast < int64_t > ( bits );
}

double script::py_from_ordered ( int64_t ordered ) {
	uint64_t bits = ordered < 0 ? ( static_cast < uint64_t > ( -ordered ) | 0x8000000000000000ull ) : static_cast < uint64_t > ( ordered );
	double made = 0.0;

	__builtin_memcpy ( &made, &bits, 8 );

	return made;
}

bool script::py_math_log ( machine& m, const value& one, double& part, int64_t& twos ) {
	twos = 0;

	if ( one.type == kind::BIG ) {
		value zero = make_int ( 0 );
		value below;

		if ( !vm_binary ( m, op::LESS, one, zero, below ) )
			return false;

		if ( truthy ( below ) )
			return py_domain ( m, "expected a positive input", 0.0, false );

		part = base::big_to_real ( one.flag, one.ref->digits );

		if ( py_finite ( part ) )
			return true;

		value rest = one;
		value limit = make_int ( 4611686018427387904ll );

		for ( ;; ) {
			value large;

			if ( !vm_binary ( m, op::GREATER_EQUAL, rest, limit, large ) )
				return false;

			if ( !truthy ( large ) )
				break;

			value smaller;

			if ( !vm_binary ( m, op::SHIFT_RIGHT, rest, make_int ( 32 ), smaller ) )
				return false;

			rest = smaller;
			twos += 32;
		}

		int64_t exponent = 0;

		part = py_frexp ( as_real ( rest ), exponent );
		twos += exponent;

		return true;
	}

	if ( !py_real_arg ( m, one, part ) )
		return false;

	if ( part <= 0.0 )
		return py_domain ( m, "expected a positive input", part, one.type == kind::REAL );

	return true;
}

bool script::py_math_count ( machine& m, py which, const py_args& given ) {
	const char* name = py_names [ static_cast < int32_t > ( which ) ];
	int32_t least = 1;
	int32_t most = 1;
	int32_t form = 0;
	const char* first = "";
	const char* second = "";
	const char* allowed = "";
	base::writer text;

	switch ( which ) {
		case py::MATH_GCD:
		case py::MATH_LCM:
		case py::MATH_HYPOT:
			least = 0;
			most = 1 << 30;
			break;
		case py::MATH_POW:
		case py::MATH_ATAN2:
		case py::MATH_COPYSIGN:
		case py::MATH_FMOD:
		case py::MATH_REMAINDER:
		case py::MATH_LDEXP:
		case py::MATH_COMB:
		case py::MATH_DIST:
		case py::MATH_SUMPROD:
			least = 2;
			most = 2;
			form = 1;
			break;
		case py::MATH_FMA:
			least = 3;
			most = 3;
			form = 1;
			break;
		case py::MATH_LOG:
		case py::MATH_PERM:
			most = 2;
			form = 1;
			break;
		case py::MATH_ISCLOSE:
			least = 2;
			most = 2;
			form = 2;
			first = "a";
			second = "b";
			allowed = "rel_tol";
			break;
		case py::MATH_NEXTAFTER:
			least = 2;
			most = 2;
			form = 2;
			first = "x";
			second = "y";
			allowed = "steps";
			break;
		case py::MATH_PROD:
			form = 2;
			first = "iterable";
			allowed = "start";
			break;
		default:
			break;
	}

	if ( given.named ) {
		for ( int32_t i = 0; i < given.named->ref->keys.count ( ); i++ ) {
			const char* key = given.named->ref->keys [ i ].ref->text.get ( ) ? given.named->ref->keys [ i ].ref->text.get ( ) : "";

			if ( base::equal ( key, allowed ) || ( which == py::MATH_ISCLOSE && base::equal ( key, "abs_tol" ) ) )
				continue;

			if ( form == 2 ) {
				const char* choices [ 2 ] = { allowed, which == py::MATH_ISCLOSE ? "abs_tol" : "" };
				const char* best = nullptr;
				int32_t best_cost = 1 << 30;

				text.add ( name ).add ( "() got an unexpected keyword argument '" ).add ( key ).add ( "'" );

				for ( int32_t c = 0; c < 2; c++ ) {
					if ( !choices [ c ] [ 0 ] )
						continue;

					int32_t limit = base::suggestion_limit ( key, choices [ c ] );

					limit = limit < best_cost - 1 ? limit : best_cost - 1;

					int32_t cost = base::suggestion_distance ( key, choices [ c ], limit );

					if ( cost <= limit ) {
						best = choices [ c ];
						best_cost = cost;
					}
				}

				if ( best )
					text.add ( ". Did you mean '" ).add ( best ).add ( "'?" );
			} else {
				text.add ( "math." ).add ( name ).add ( "() takes no keyword arguments" );
			}

			return vm_raise ( m, "TypeError", text.get ( ) );
		}
	}

	if ( given.count >= least && given.count <= most )
		return true;

	if ( form == 0 ) {
		text.add ( "math." ).add ( name ).add ( "() takes exactly one argument (" ).number ( given.count ).add ( " given)" );
	} else if ( form == 1 ) {
		text.add ( name ).add ( " expected " );

		if ( least != most )
			text.add ( given.count < least ? "at least " : "at most " );

		int32_t wanted = given.count < least ? least : most;

		text.number ( wanted ).add ( wanted == 1 ? " argument, got " : " arguments, got " ).number ( given.count );
	} else if ( given.count > most || which != py::MATH_ISCLOSE ) {
		text.add ( name ).add ( "() takes exactly " ).number ( most ).add ( most == 1 ? " positional argument (" : " positional arguments (" ).number ( given.count ).add ( " given)" );
	} else {
		text.add ( name ).add ( "() missing required argument '" ).add ( given.count == 0 ? first : second ).add ( "' (pos " ).number ( given.count + 1 ).add ( ")" );
	}

	return vm_raise ( m, "TypeError", text.get ( ) );
}

bool script::py_math ( machine& m, py which, py_args& given, value& out ) {
	const char* name = py_names [ static_cast < int32_t > ( which ) ];

	if ( !py_math_count ( m, which, given ) )
		return false;

	switch ( which ) {
		case py::MATH_FACTORIAL:
		case py::MATH_GCD:
		case py::MATH_LCM:
		case py::MATH_COMB:
		case py::MATH_PERM:
		case py::MATH_ISQRT:
			return py_math_whole ( m, which, given, out );
		case py::MATH_FLOOR:
		case py::MATH_CEIL:
		case py::MATH_TRUNC:
			return py_math_round ( m, which, given, out );
		case py::MATH_PROD:
		case py::MATH_FSUM:
		case py::MATH_DIST:
		case py::MATH_HYPOT:
		case py::MATH_ISCLOSE:
		case py::MATH_SUMPROD:
		case py::MATH_NEXTAFTER:
		case py::MATH_FMA:
			return py_math_many ( m, which, given, out );
		case py::MATH_ATAN2:
		case py::MATH_POW:
		case py::MATH_COPYSIGN:
		case py::MATH_FMOD:
		case py::MATH_REMAINDER:
		case py::MATH_LDEXP:
			return py_math_two ( m, which, given, out );
		case py::MATH_LOG:
			if ( !py_need ( m, name, given, 1, 2 ) )
				return false;

			if ( given.count == 2 )
				return py_math_two ( m, which, given, out );

			break;
		default:
			if ( !py_need ( m, name, given, 1, 1 ) )
				return false;

			break;
	}

	return py_math_one ( m, which, given.items [ 0 ], out );
}

bool script::py_math_whole ( machine& m, py which, py_args& given, value& out ) {
	const char* name = py_names [ static_cast < int32_t > ( which ) ];
	value zero = make_int ( 0 );
	value one = make_int ( 1 );

	if ( which == py::MATH_GCD || which == py::MATH_LCM ) {
		out = which == py::MATH_GCD ? zero : one;

		for ( int32_t i = 0; i < given.count; i++ ) {
			value next;
			value below;

			if ( !py_whole_arg ( m, given.items [ i ], next ) || !vm_binary ( m, op::LESS, next, zero, below ) )
				return false;

			if ( truthy ( below ) && !vm_unary ( m, op::NEGATE, next, next ) )
				return false;

			value a = out;
			value b = next;

			for ( ;; ) {
				value done;

				if ( !vm_binary ( m, op::EQUAL, b, zero, done ) )
					return false;

				if ( truthy ( done ) )
					break;

				value rest;

				if ( !vm_binary ( m, op::REMAINDER, a, b, rest ) )
					return false;

				a = b;
				b = rest;
			}

			if ( which == py::MATH_GCD ) {
				out = a;
				continue;
			}

			value empty;

			if ( !vm_binary ( m, op::EQUAL, a, zero, empty ) )
				return false;

			if ( truthy ( empty ) ) {
				out = zero;
				continue;
			}

			value part;

			if ( !vm_binary ( m, op::FLOOR_DIVIDE, out, a, part ) || !vm_binary ( m, op::MULTIPLY, part, next, out ) )
				return false;
		}

		return true;
	}

	value n;
	value below;

	if ( !py_need ( m, name, given, which == py::MATH_COMB ? 2 : 1, which == py::MATH_COMB || which == py::MATH_PERM ? 2 : 1 ) )
		return false;

	if ( !py_whole_arg ( m, given.items [ 0 ], n ) || !vm_binary ( m, op::LESS, n, zero, below ) )
		return false;

	bool alone = which == py::MATH_PERM && ( given.count < 2 || given.items [ 1 ].type == kind::NONE );

	if ( which == py::MATH_FACTORIAL || alone ) {
		if ( truthy ( below ) )
			return vm_raise ( m, "ValueError", "factorial() not defined for negative values" );

		if ( n.type != kind::INT )
			return vm_raise ( m, "OverflowError", "factorial() argument should not exceed 9223372036854775807" );

		out = one;

		for ( int64_t i = 2; i <= n.whole; i++ ) {
			value made;

			if ( !vm_binary ( m, op::MULTIPLY, out, make_int ( i ), made ) )
				return false;

			out = made;
		}

		return true;
	}

	if ( which == py::MATH_ISQRT ) {
		if ( truthy ( below ) )
			return vm_raise ( m, "ValueError", "isqrt() argument must be nonnegative" );

		value empty;

		if ( !vm_binary ( m, op::EQUAL, n, zero, empty ) )
			return false;

		if ( truthy ( empty ) ) {
			out = zero;

			return true;
		}

		value guess = n;

		for ( ;; ) {
			value split;
			value both;
			value next;
			value smaller;

			if ( !vm_binary ( m, op::FLOOR_DIVIDE, n, guess, split ) || !vm_binary ( m, op::ADD, guess, split, both ) || !vm_binary ( m, op::SHIFT_RIGHT, both, one, next ) || !vm_binary ( m, op::LESS, next, guess, smaller ) )
				return false;

			if ( !truthy ( smaller ) )
				break;

			guess = next;
		}

		out = guess;

		return true;
	}

	value k;
	value small;

	if ( truthy ( below ) )
		return vm_raise ( m, "ValueError", "n must be a non-negative integer" );

	if ( !py_whole_arg ( m, given.items [ 1 ], k ) || !vm_binary ( m, op::LESS, k, zero, small ) )
		return false;

	if ( truthy ( small ) )
		return vm_raise ( m, "ValueError", "k must be a non-negative integer" );

	value over;

	if ( !vm_binary ( m, op::GREATER, k, n, over ) )
		return false;

	if ( truthy ( over ) ) {
		out = zero;

		return true;
	}

	value steps = k;
	value first;

	if ( which == py::MATH_COMB ) {
		value other;
		value less;

		if ( !vm_binary ( m, op::SUBTRACT, n, k, other ) || !vm_binary ( m, op::LESS, other, k, less ) )
			return false;

		if ( truthy ( less ) )
			steps = other;
	}

	if ( steps.type != kind::INT )
		return vm_raise ( m, "OverflowError", which == py::MATH_COMB ? "min(n - k, k) must not exceed 9223372036854775807" : "k must not exceed 9223372036854775807" );

	if ( !vm_binary ( m, op::SUBTRACT, n, steps, first ) )
		return false;

	out = one;

	for ( int64_t i = 1; i <= steps.whole; i++ ) {
		value factor;
		value grown;

		if ( !vm_binary ( m, op::ADD, first, make_int ( i ), factor ) || !vm_binary ( m, op::MULTIPLY, out, factor, grown ) )
			return false;

		out = grown;

		if ( which == py::MATH_COMB && !vm_binary ( m, op::FLOOR_DIVIDE, grown, make_int ( i ), out ) )
			return false;
	}

	return true;
}

bool script::py_math_round ( machine& m, py which, py_args& given, value& out ) {
	if ( !py_need ( m, py_names [ static_cast < int32_t > ( which ) ], given, 1, 1 ) )
		return false;

	const value& one = given.items [ 0 ];

	if ( one.type == kind::INT || one.type == kind::BIG ) {
		out = one;

		return true;
	}

	if ( one.type == kind::BOOL ) {
		out = make_int ( one.flag ? 1 : 0 );

		return true;
	}

	if ( one.type == kind::INSTANCE ) {
		bool found = false;

		if ( !py_dunder ( m, one, which == py::MATH_FLOOR ? "__floor__" : which == py::MATH_CEIL ? "__ceil__" : "__trunc__", nullptr, 0, out, found ) )
			return false;

		if ( found )
			return true;
	}

	if ( one.type != kind::REAL && which == py::MATH_TRUNC ) {
		base::writer text;

		text.add ( "type " ).add ( type_name_in ( one, style::PYTHON ) ).add ( " doesn't define __trunc__ method" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	double x = 0.0;

	if ( !py_real_arg ( m, one, x ) )
		return false;

	if ( x != x )
		return vm_raise ( m, "ValueError", "cannot convert float NaN to integer" );

	if ( !py_finite ( x ) )
		return vm_raise ( m, "OverflowError", "cannot convert float infinity to integer" );

	double made = which == py::MATH_FLOOR || ( which == py::MATH_TRUNC && x >= 0.0 ) ? base::floor_wide ( x ) : -base::floor_wide ( -x );

	if ( made > -9.0e18 && made < 9.0e18 ) {
		out = make_int ( static_cast < int64_t > ( made ) );

		return true;
	}

	value real = make_real ( made );

	return py_call ( m, static_cast < int32_t > ( py::INT ), "int", &real, 1, out );
}

bool script::py_math_many ( machine& m, py which, py_args& given, value& out ) {
	const char* name = py_names [ static_cast < int32_t > ( which ) ];

	if ( which == py::MATH_HYPOT ) {
		base::list < double > items;

		for ( int32_t i = 0; i < given.count; i++ ) {
			double x = 0.0;

			if ( !py_real_arg ( m, given.items [ i ], x ) )
				return false;

			items.push ( x );
		}

		out = make_real ( py_scaled_norm ( items ) );

		return true;
	}

	if ( which == py::MATH_FMA ) {
		double x = 0.0;
		double y = 0.0;
		double z = 0.0;

		if ( !py_need ( m, name, given, 3, 3 ) || !py_real_arg ( m, given.items [ 0 ], x ) || !py_real_arg ( m, given.items [ 1 ], y ) || !py_real_arg ( m, given.items [ 2 ], z ) )
			return false;

		double plain = x * y + z;
		double sx = x < 0.0 ? -x : x;
		double sy = y < 0.0 ? -y : y;

		if ( !py_finite ( x ) || !py_finite ( y ) || !py_finite ( z ) ) {
			double made = py_finite ( x ) && py_finite ( y ) ? z : plain;

			if ( made != made && x == x && y == y && z == z )
				return vm_raise ( m, "ValueError", "invalid operation in fma" );

			out = make_real ( made );

			return true;
		}

		if ( sx > 1.0e290 || sy > 1.0e290 ) {
			if ( !py_finite ( plain ) )
				return vm_raise ( m, "OverflowError", "overflow in fma" );

			out = make_real ( plain );

			return true;
		}

		double high = 0.0;
		double low = 0.0;
		base::list < double > parts;

		base::exact_product ( x, y, high, low );
		parts.push ( high );
		parts.push ( low );
		parts.push ( z );

		double made = py_fsum ( parts );

		if ( !py_finite ( made ) || !py_finite ( high ) )
			return vm_raise ( m, "OverflowError", "overflow in fma" );

		out = make_real ( made );

		return true;
	}

	if ( which == py::MATH_ISCLOSE || which == py::MATH_NEXTAFTER ) {
		double a = 0.0;
		double b = 0.0;

		if ( !py_need ( m, name, given, 2, 2 ) || !py_real_arg ( m, given.items [ 0 ], a ) || !py_real_arg ( m, given.items [ 1 ], b ) )
			return false;

		if ( which == py::MATH_NEXTAFTER ) {
			value steps = py_keyword ( given, "steps" );
			uint64_t count = 1;

			if ( !vm_is_missing ( steps ) && steps.type != kind::NONE ) {
				value whole;
				value below;

				if ( !py_whole_arg ( m, steps, whole ) || !vm_binary ( m, op::LESS, whole, make_int ( 0 ), below ) )
					return false;

				if ( truthy ( below ) )
					return vm_raise ( m, "ValueError", "steps must be a non-negative integer" );

				count = whole.type == kind::INT ? static_cast < uint64_t > ( whole.whole ) : 0xFFFFFFFFFFFFFFFFull;
			}

			if ( a != a || b != b ) {
				out = make_real ( a + b );

				return true;
			}

			if ( a == b || count == 0 ) {
				out = make_real ( count == 0 ? a : b );

				return true;
			}

			int64_t from = py_ordered_bits ( a );
			int64_t to = py_ordered_bits ( b );
			uint64_t gap = from < to ? static_cast < uint64_t > ( to ) - static_cast < uint64_t > ( from ) : static_cast < uint64_t > ( from ) - static_cast < uint64_t > ( to );

			if ( count >= gap ) {
				out = make_real ( b );

				return true;
			}

			out = make_real ( py_from_ordered ( from < to ? static_cast < int64_t > ( static_cast < uint64_t > ( from ) + count ) : static_cast < int64_t > ( static_cast < uint64_t > ( from ) - count ) ) );

			return true;
		}

		double relative = 1.0e-9;
		double absolute = 0.0;
		value named = py_keyword ( given, "rel_tol" );

		if ( !vm_is_missing ( named ) && !py_real_arg ( m, named, relative ) )
			return false;

		named = py_keyword ( given, "abs_tol" );

		if ( !vm_is_missing ( named ) && !py_real_arg ( m, named, absolute ) )
			return false;

		if ( relative < 0.0 || absolute < 0.0 )
			return vm_raise ( m, "ValueError", "tolerances must be non-negative" );

		if ( a == b ) {
			out = make_bool ( true );

			return true;
		}

		if ( ( a == a && !py_finite ( a ) ) || ( b == b && !py_finite ( b ) ) ) {
			out = make_bool ( false );

			return true;
		}

		double gap = a > b ? a - b : b - a;
		double sa = a < 0.0 ? -a : a;
		double sb = b < 0.0 ? -b : b;

		out = make_bool ( gap <= relative * sb || gap <= relative * sa || gap <= absolute );

		return true;
	}

	if ( which == py::MATH_PROD || which == py::MATH_FSUM ) {
		base::list < value > items;

		if ( !py_need ( m, name, given, 1, 1 ) || !py_iterate ( m, given.items [ 0 ], items ) )
			return false;

		if ( which == py::MATH_PROD ) {
			value start = py_keyword ( given, "start" );

			out = vm_is_missing ( start ) ? make_int ( 1 ) : start;

			for ( const value& each : items ) {
				value made;

				if ( !vm_binary ( m, op::MULTIPLY, out, each, made ) )
					return false;

				out = made;
			}

			return true;
		}

		base::list < double > reals;

		for ( const value& each : items ) {
			double real = 0.0;

			if ( !py_real_arg ( m, each, real ) )
				return false;

			reals.push ( real );
		}

		double made = py_fsum ( reals );

		if ( made != made ) {
			bool infinite_plus = false;
			bool infinite_minus = false;
			bool missing = false;

			for ( double x : reals ) {
				infinite_plus = infinite_plus || x > 1.7976931348623157e308;
				infinite_minus = infinite_minus || x < -1.7976931348623157e308;
				missing = missing || x != x;
			}

			if ( infinite_plus && infinite_minus && !missing )
				return vm_raise ( m, "ValueError", "-inf + inf in fsum" );
		}

		out = make_real ( made );

		return true;
	}

	base::list < value > p;
	base::list < value > q;

	if ( !py_need ( m, name, given, 2, 2 ) || !py_iterate ( m, given.items [ 0 ], p ) || !py_iterate ( m, given.items [ 1 ], q ) )
		return false;

	if ( p.count ( ) != q.count ( ) )
		return vm_raise ( m, "ValueError", which == py::MATH_DIST ? "both points must have the same number of dimensions" : "Inputs are not the same length" );

	bool whole = true;
	bool plain = true;

	for ( int32_t i = 0; i < p.count ( ); i++ ) {
		whole = whole && ( p [ i ].type == kind::INT || p [ i ].type == kind::BIG || p [ i ].type == kind::BOOL ) && ( q [ i ].type == kind::INT || q [ i ].type == kind::BIG || q [ i ].type == kind::BOOL );
		plain = plain && numeric ( p [ i ] ) && numeric ( q [ i ] );
	}

	if ( which == py::MATH_SUMPROD && ( whole || !plain ) ) {
		out = make_int ( 0 );

		for ( int32_t i = 0; i < p.count ( ); i++ ) {
			value product;
			value made;

			if ( !vm_binary ( m, op::MULTIPLY, p [ i ], q [ i ], product ) || !vm_binary ( m, op::ADD, out, product, made ) )
				return false;

			out = made;
		}

		return true;
	}

	base::list < double > parts;

	for ( int32_t i = 0; i < p.count ( ); i++ ) {
		double a = 0.0;
		double b = 0.0;

		if ( !py_real_arg ( m, p [ i ], a ) || !py_real_arg ( m, q [ i ], b ) )
			return false;

		if ( which == py::MATH_DIST ) {
			parts.push ( a - b );
			continue;
		}

		double high = 0.0;
		double low = 0.0;

		base::exact_product ( a, b, high, low );
		parts.push ( high );

		if ( py_finite ( high ) )
			parts.push ( low );
	}

	out = make_real ( which == py::MATH_DIST ? py_scaled_norm ( parts ) : py_fsum ( parts ) );

	return true;
}

bool script::py_math_one ( machine& m, py which, const value& given, value& out ) {
	const double half_turn = 3.141592653589793;
	const double ln2 = 0.6931471805599453;
	double x = 0.0;

	if ( which == py::MATH_LOG || which == py::MATH_LOG2 || which == py::MATH_LOG10 ) {
		int64_t twos = 0;

		if ( !py_math_log ( m, given, x, twos ) )
			return false;

		if ( which == py::MATH_LOG ) {
			out = make_real ( base::logarithm_wide ( x ) + static_cast < double > ( twos ) * ln2 );

			return true;
		}

		if ( which == py::MATH_LOG2 ) {
			int64_t exponent = 0;
			double part = py_frexp ( x, exponent );

			out = make_real ( part == 0.5 ? static_cast < double > ( exponent - 1 + twos ) : base::logarithm_wide ( x ) / ln2 + static_cast < double > ( twos ) );

			return true;
		}

		double power = 1.0;

		for ( int32_t k = 0; k <= 22 && twos == 0; k++ ) {
			if ( power == x ) {
				out = make_real ( static_cast < double > ( k ) );

				return true;
			}

			power *= 10.0;
		}

		out = make_real ( base::logarithm_wide ( x ) / 2.302585092994046 + static_cast < double > ( twos ) * 0.30102999566398120 );

		return true;
	}

	if ( !py_real_arg ( m, given, x ) )
		return false;

	bool finite = py_finite ( x );

	if ( which == py::MATH_ISFINITE || which == py::MATH_ISINF || which == py::MATH_ISNAN ) {
		out = make_bool ( which == py::MATH_ISFINITE ? finite : which == py::MATH_ISINF ? x == x && !finite : x != x );

		return true;
	}

	if ( which == py::MATH_MODF || which == py::MATH_FREXP ) {
		value pair = make_list ( *m.memory );
		bool negative = x < 0.0 || ( x == 0.0 && 1.0 / x < 0.0 );

		pair.ref->frozen = true;

		if ( which == py::MATH_MODF ) {
			double whole = !finite ? x : x < 0.0 ? -base::floor_wide ( -x ) : base::floor_wide ( x );
			double part = finite ? x - whole : x == x ? 0.0 : x;

			if ( part == 0.0 )
				part = negative ? -0.0 : 0.0;

			pair.ref->items.push ( make_real ( part ) );
			pair.ref->items.push ( make_real ( whole ) );
		} else {
			int64_t exponent = 0;
			double part = py_frexp ( x, exponent );

			pair.ref->items.push ( make_real ( part ) );
			pair.ref->items.push ( make_int ( exponent ) );
		}

		out = pair;

		return true;
	}

	const char* message = "math domain error";
	bool grows = false;
	bool bad = false;
	double made = 0.0;
	double size = x < 0.0 ? -x : x;
	bool keeps_zero = which == py::MATH_SIN || which == py::MATH_TAN || which == py::MATH_ASIN || which == py::MATH_ATAN || which == py::MATH_SINH || which == py::MATH_TANH || which == py::MATH_ASINH || which == py::MATH_ATANH || which == py::MATH_LOG1P || which == py::MATH_EXPM1 || which == py::MATH_ERF || which == py::MATH_CBRT;

	if ( x == 0.0 && keeps_zero ) {
		out = make_real ( x );

		return true;
	}

	switch ( which ) {
		case py::MATH_SQRT:
			message = "expected a nonnegative input";
			bad = x < 0.0;
			made = bad ? 0.0 : base::root_wide ( x );
			break;
		case py::MATH_SIN:
		case py::MATH_COS:
		case py::MATH_TAN:
			message = "expected a finite input";
			bad = x == x && !finite;

			if ( !bad )
				made = which == py::MATH_SIN ? base::sine_wide ( x ) : which == py::MATH_COS ? base::cosine_wide ( x ) : base::sine_wide ( x ) / base::cosine_wide ( x );

			break;
		case py::MATH_ASIN:
		case py::MATH_ACOS: {
			message = "expected a number in range from -1 up to 1";
			bad = x < -1.0 || x > 1.0;

			double side = bad ? 0.0 : base::root_wide ( 1.0 - x * x );

			made = which == py::MATH_ASIN ? real_atan2 ( x, side ) : real_atan2 ( side, x );
			break;
		}
		case py::MATH_ATAN:
			made = !finite && x == x ? ( x > 0.0 ? half_turn / 2.0 : -half_turn / 2.0 ) : real_atan2 ( x, 1.0 );
			break;
		case py::MATH_SINH:
			grows = true;
			made = !finite ? x : ( base::exponent_minus_one ( x ) - base::exponent_minus_one ( -x ) ) / 2.0;
			break;
		case py::MATH_COSH:
			grows = true;
			made = !finite ? size : ( base::exponent_wide ( x ) + base::exponent_wide ( -x ) ) / 2.0;
			break;
		case py::MATH_TANH: {
			double grown = base::exponent_minus_one ( 2.0 * size );
			double part = size > 22.0 ? 1.0 : grown / ( grown + 2.0 );

			made = x != x ? x : x < 0.0 ? -part : part;
			break;
		}
		case py::MATH_ASINH: {
			double part = !finite ? size : size > 1.0e8 ? base::logarithm_wide ( size ) + ln2 : base::logarithm_plus_one ( size + size * size / ( 1.0 + base::root_wide ( 1.0 + size * size ) ) );

			made = x != x ? x : x < 0.0 ? -part : part;
			break;
		}
		case py::MATH_ACOSH:
			message = "expected argument value not less than 1";
			bad = x < 1.0;
			made = bad || !finite ? x : x > 1.0e8 ? base::logarithm_wide ( x ) + ln2 : base::logarithm_plus_one ( ( x - 1.0 ) + base::root_wide ( ( x - 1.0 ) * ( x + 1.0 ) ) );
			break;
		case py::MATH_ATANH:
			message = "expected a number between -1 and 1";
			bad = x <= -1.0 || x >= 1.0;
			made = bad ? 0.0 : 0.5 * base::logarithm_plus_one ( 2.0 * x / ( 1.0 - x ) );
			break;
		case py::MATH_LOG1P:
			message = "expected argument value > -1";
			bad = x <= -1.0;
			made = bad ? 0.0 : base::logarithm_plus_one ( x );
			break;
		case py::MATH_EXPM1:
			grows = true;
			made = base::exponent_minus_one ( x );
			break;
		case py::MATH_EXP:
			grows = true;
			made = base::exponent_wide ( x );
			break;
		case py::MATH_EXP2:
			grows = true;
			made = base::power_exact ( 2.0, x );
			break;
		case py::MATH_CBRT:
			made = base::cube_root ( x );
			break;
		case py::MATH_FABS:
			made = size;
			break;
		case py::MATH_RADIANS:
			made = x * ( half_turn / 180.0 );
			break;
		case py::MATH_DEGREES:
			made = x * ( 180.0 / half_turn );
			break;
		case py::MATH_ERF:
		case py::MATH_ERFC:
			made = py_erf ( x, which == py::MATH_ERFC );
			break;
		case py::MATH_GAMMA:
			message = "expected a noninteger or positive integer";
			grows = true;
			bad = x <= 0.0 && x == base::floor_wide ( x );
			made = bad ? 0.0 : !finite ? x : py_gamma ( x );
			break;
		case py::MATH_LGAMMA:
			message = "expected a noninteger or positive integer";
			grows = true;
			bad = finite && x <= 0.0 && x == base::floor_wide ( x );
			made = bad ? 0.0 : !finite ? ( x == x ? size : x ) : py_log_gamma ( x );
			break;
		case py::MATH_ULP: {
			if ( !finite ) {
				made = x == x ? size : x;
				break;
			}

			int64_t above = py_ordered_bits ( size ) + 1;
			double next = py_from_ordered ( above );

			made = py_finite ( next ) ? next - size : size - py_from_ordered ( above - 2 );
			break;
		}
		default:
			return vm_fail ( m, "unknown math function" );
	}

	if ( x == x && ( bad || made != made ) )
		return py_domain ( m, message, x, true );

	if ( finite && made == made && !py_finite ( made ) ) {
		if ( grows )
			return vm_raise ( m, "OverflowError", "math range error" );

		return py_domain ( m, message, x, true );
	}

	out = make_real ( made );

	return true;
}

bool script::py_math_two ( machine& m, py which, py_args& given, value& out ) {
	if ( !py_need ( m, py_names [ static_cast < int32_t > ( which ) ], given, 2, 2 ) )
		return false;

	if ( which == py::MATH_LOG ) {
		double x = 0.0;
		double b = 0.0;
		int64_t x_twos = 0;
		int64_t b_twos = 0;

		if ( !py_math_log ( m, given.items [ 0 ], x, x_twos ) || !py_math_log ( m, given.items [ 1 ], b, b_twos ) )
			return false;

		double top = base::logarithm_wide ( x ) + static_cast < double > ( x_twos ) * 0.6931471805599453;
		double bottom = base::logarithm_wide ( b ) + static_cast < double > ( b_twos ) * 0.6931471805599453;

		if ( bottom == 0.0 )
			return vm_raise ( m, "ZeroDivisionError", "division by zero" );

		out = make_real ( top / bottom );

		return true;
	}

	double x = 0.0;
	double y = 0.0;

	if ( !py_real_arg ( m, given.items [ 0 ], x ) )
		return false;

	bool finite = py_finite ( x );

	if ( which == py::MATH_LDEXP ) {
		value shift;
		value below;

		if ( !py_whole_arg ( m, given.items [ 1 ], shift ) || !vm_binary ( m, op::LESS, shift, make_int ( 0 ), below ) )
			return false;

		if ( x == 0.0 || !finite ) {
			out = make_real ( x );

			return true;
		}

		int64_t steps = shift.type == kind::INT ? shift.whole : truthy ( below ) ? -4000 : 4000;
		int64_t exponent = 0;
		double part = py_frexp ( x, exponent );

		steps = steps > 4000 ? 4000 : steps < -4000 ? -4000 : steps;

		int64_t total = exponent + steps;

		if ( total > 1024 )
			return vm_raise ( m, "OverflowError", "math range error" );

		if ( total < -1075 )
			out = make_real ( x < 0.0 ? -0.0 : 0.0 );
		else if ( total >= -1021 )
			out = make_real ( part * 2.0 * py_power_of_two ( total - 1 ) );
		else
			out = make_real ( ( part * py_power_of_two ( total + 64 ) ) * py_power_of_two ( -64 ) );

		return true;
	}

	if ( !py_real_arg ( m, given.items [ 1 ], y ) )
		return false;

	bool both = finite && py_finite ( y );

	switch ( which ) {
		case py::MATH_ATAN2:
			out = make_real ( real_atan2 ( x, y ) );
			return true;
		case py::MATH_COPYSIGN:
			out = make_real ( ( y < 0.0 || ( y == 0.0 && 1.0 / y < 0.0 ) ) == ( x < 0.0 || ( x == 0.0 && 1.0 / x < 0.0 ) ) ? x : -x );
			return true;
		case py::MATH_POW: {
			double made = base::power_exact ( x, y );

			if ( both && made != made )
				return vm_raise ( m, "ValueError", "math domain error" );

			if ( both && !py_finite ( made ) )
				return x == 0.0 ? vm_raise ( m, "ValueError", "math domain error" ) : vm_raise ( m, "OverflowError", "math range error" );

			out = make_real ( made );
			return true;
		}
		case py::MATH_FMOD:
		case py::MATH_REMAINDER: {
			if ( x != x || y != y ) {
				out = make_real ( x + y );

				return true;
			}

			if ( !finite || y == 0.0 )
				return vm_raise ( m, "ValueError", "math domain error" );

			if ( !py_finite ( y ) ) {
				out = make_real ( x );

				return true;
			}

			if ( which == py::MATH_FMOD ) {
				out = make_real ( py_fmod ( x, y ) );

				return true;
			}

			double size = y < 0.0 ? -y : y;
			double whole = x < 0.0 ? -x : x;
			double rest = py_fmod ( whole, size );
			double half = size / 2.0;

			if ( rest > half || ( rest == half && py_fmod ( ( whole - rest ) / size, 2.0 ) == 1.0 ) )
				rest -= size;

			out = make_real ( x < 0.0 ? -rest : rest );

			return true;
		}
		default:
			return vm_fail ( m, "unknown math function" );
	}
}