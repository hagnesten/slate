#include "script/py_bigint/py_bigint.h"

int32_t script::py_big_order ( bool a_negative, const limbs& a, bool b_negative, const limbs& b ) {
	if ( a_negative != b_negative )
		return a_negative ? -1 : 1;

	int32_t order = big_compare ( a, b );

	return a_negative ? -order : order;
}

bool script::py_big_power ( machine& m, bool negative, const limbs& a, int64_t exponent, value& out ) {
	if ( big_bit_length ( a ) > 1 && ( exponent > py_big_bit_limit || big_bit_length ( a ) * exponent > py_big_bit_limit ) )
		return vm_raise ( m, "MemoryError", "the power is too large" );

	limbs made;
	limbs square = a;

	made.push ( 1 );

	for ( int64_t left = exponent; left > 0; left >>= 1 ) {
		if ( left & 1 )
			big_multiply ( made, square, made );

		if ( left > 1 )
			big_multiply ( square, square, square );
	}

	out = make_big ( *m.memory, negative && ( exponent & 1 ) != 0, made );

	return true;
}

bool script::py_big_bits ( machine& m, op how, bool a_negative, const limbs& a, bool b_negative, const limbs& b, value& out ) {
	int32_t size = ( a.count ( ) > b.count ( ) ? a.count ( ) : b.count ( ) ) + 1;
	limbs left;
	limbs right;
	limbs made;
	bool negative = false;

	big_twos ( a_negative, a, size, left );
	big_twos ( b_negative, b, size, right );
	made.resize ( size );

	for ( int32_t i = 0; i < size; i++ )
		made [ i ] = how == op::BIT_AND ? ( left [ i ] & right [ i ] ) : how == op::BIT_OR ? ( left [ i ] | right [ i ] ) : ( left [ i ] ^ right [ i ] );

	limbs size_out;

	big_from_twos ( made, negative, size_out );
	out = make_big ( *m.memory, negative, size_out );

	return true;
}

bool script::py_big_divide ( machine& m, op how, bool a_negative, const limbs& a, bool b_negative, const limbs& b, value& out ) {
	if ( b.empty ( ) )
		return vm_raise ( m, "ZeroDivisionError", how == op::REMAINDER ? "integer modulo by zero" : "integer division or modulo by zero" );

	limbs quotient;
	limbs remainder;

	big_divide ( a, b, quotient, remainder );

	bool split = a_negative != b_negative;

	if ( split && !remainder.empty ( ) ) {
		limbs one;

		one.push ( 1 );
		big_add ( quotient, one, quotient );
		big_subtract ( b, remainder, remainder );
	}

	if ( how == op::FLOOR_DIVIDE )
		out = make_big ( *m.memory, split && !quotient.empty ( ), quotient );
	else
		out = make_big ( *m.memory, b_negative && !remainder.empty ( ), remainder );

	return true;
}

bool script::py_big_math ( machine& m, op how, const value& a, const value& b, value& out, bool& handled ) {
	bool a_negative = false;
	bool b_negative = false;
	limbs left;
	limbs right;
	limbs made;
	bool negative = false;

	handled = whole_parts ( a, a_negative, left ) && whole_parts ( b, b_negative, right );

	if ( !handled )
		return true;

	switch ( how ) {
		case op::ADD:
		case op::SUBTRACT:
			big_signed_add ( a_negative, left, how == op::SUBTRACT ? !b_negative && !right.empty ( ) : b_negative, right, negative, made );
			out = make_big ( *m.memory, negative, made );

			return true;
		case op::MULTIPLY:
			big_multiply ( left, right, made );
			out = make_big ( *m.memory, a_negative != b_negative && !made.empty ( ), made );

			return true;
		case op::DIVIDE: {
			if ( right.empty ( ) )
				return vm_raise ( m, "ZeroDivisionError", "division by zero" );

			double top = big_to_real ( a_negative, left );
			double bottom = big_to_real ( b_negative, right );

			if ( top - top != 0.0 || bottom - bottom != 0.0 )
				return vm_raise ( m, "OverflowError", "integer division result too large for a float" );

			out = make_real ( top / bottom );

			return true;
		}
		case op::FLOOR_DIVIDE:
		case op::REMAINDER:
			return py_big_divide ( m, how, a_negative, left, b_negative, right, out );
		case op::POWER: {
			if ( b_negative ) {
				double top = big_to_real ( a_negative, left );

				if ( left.empty ( ) )
					return vm_raise ( m, "ZeroDivisionError", "0.0 cannot be raised to a negative power" );

				value real_left = make_real ( top );
				value real_right = make_real ( big_to_real ( b_negative, right ) );

				return vm_binary ( m, how, real_left, real_right, out );
			}

			int64_t exponent = 0;

			if ( !big_fits_whole ( false, right, exponent ) ) {
				if ( big_bit_length ( left ) <= 1 ) {
					made = left;
					out = make_big ( *m.memory, a_negative && ( right [ 0 ] & 1u ) != 0, made );

					return true;
				}

				return vm_raise ( m, "MemoryError", "the power is too large" );
			}

			return py_big_power ( m, a_negative, left, exponent, out );
		}
		case op::BIT_AND:
		case op::BIT_OR:
		case op::BIT_XOR:
			return py_big_bits ( m, how, a_negative, left, b_negative, right, out );
		case op::SHIFT_LEFT:
		case op::SHIFT_RIGHT: {
			if ( b_negative )
				return vm_raise ( m, "ValueError", "negative shift count" );

			int64_t bits = 0;
			bool small = big_fits_whole ( false, right, bits );

			if ( how == op::SHIFT_LEFT ) {
				if ( left.empty ( ) ) {
					out = make_int ( 0 );

					return true;
				}

				if ( !small || bits > py_big_bit_limit )
					return vm_raise ( m, "MemoryError", "the shift is too large" );

				big_shift_left ( left, bits, made );
				out = make_big ( *m.memory, a_negative, made );

				return true;
			}

			if ( !small || bits >= big_bit_length ( left ) ) {
				out = make_int ( a_negative ? -1 : 0 );

				return true;
			}

			if ( a_negative ) {
				limbs one;

				one.push ( 1 );
				big_subtract ( left, one, made );
				big_shift_right ( made, bits, made );
				big_add ( made, one, made );
				out = make_big ( *m.memory, true, made );

				return true;
			}

			big_shift_right ( left, bits, made );
			out = make_big ( *m.memory, false, made );

			return true;
		}
		case op::EQUAL:
		case op::NOT_EQUAL:
		case op::LESS:
		case op::LESS_EQUAL:
		case op::GREATER:
		case op::GREATER_EQUAL: {
			int32_t order = py_big_order ( a_negative, left, b_negative, right );

			out = make_bool ( how == op::EQUAL ? order == 0 : how == op::NOT_EQUAL ? order != 0 : how == op::LESS ? order < 0 : how == op::LESS_EQUAL ? order <= 0 : how == op::GREATER ? order > 0 : order >= 0 );

			return true;
		}
		default:
			handled = false;

			return true;
	}
}

int32_t script::py_big_real_order ( const value& whole, double real ) {
	if ( real != real )
		return 2;

	if ( real - real != 0.0 )
		return real > 0.0 ? -1 : 1;

	bool negative = false;
	bool real_negative = false;
	limbs digits;
	limbs truncated;

	whole_parts ( whole, negative, digits );
	big_from_real ( real, real_negative, truncated );

	int32_t order = py_big_order ( negative, digits, real_negative, truncated );

	if ( order != 0 )
		return order;

	double rest = real - big_to_real ( real_negative, truncated );

	return rest > 0.0 ? -1 : rest < 0.0 ? 1 : 0;
}

bool script::py_big_real ( machine& m, const value& one, double& out ) {
	if ( one.type != kind::BIG ) {
		out = as_real ( one );

		return true;
	}

	out = big_to_real ( one.flag, one.ref->digits );

	if ( out - out != 0.0 )
		return vm_raise ( m, "OverflowError", "int too large to convert to float" );

	return true;
}

bool script::py_big_binary ( machine& m, op how, const value& a, const value& b, value& out, bool& handled ) {
	handled = false;

	if ( a.type != kind::BIG && b.type != kind::BIG )
		return true;

	if ( how == op::IS || how == op::IS_NOT || how == op::IN || how == op::NOT_IN )
		return true;

	if ( a.type == kind::REAL || b.type == kind::REAL ) {
		bool compare = how == op::EQUAL || how == op::NOT_EQUAL || how == op::LESS || how == op::LESS_EQUAL || how == op::GREATER || how == op::GREATER_EQUAL;

		if ( compare ) {
			const value& whole = a.type == kind::BIG ? a : b;
			double real = a.type == kind::BIG ? b.real : a.real;
			bool flipped = a.type != kind::BIG;
			int32_t order = py_big_real_order ( whole, real );

			if ( order == 2 ) {
				out = make_bool ( how == op::NOT_EQUAL );
			} else {
				if ( flipped )
					order = -order;

				out = make_bool ( how == op::EQUAL ? order == 0 : how == op::NOT_EQUAL ? order != 0 : how == op::LESS ? order < 0 : how == op::LESS_EQUAL ? order <= 0 : how == op::GREATER ? order > 0 : order >= 0 );
			}

			handled = true;

			return true;
		}

		double left = 0.0;
		double right = 0.0;

		if ( !py_big_real ( m, a, left ) || !py_big_real ( m, b, right ) )
			return false;

		handled = true;

		return vm_binary ( m, how, make_real ( left ), make_real ( right ), out );
	}

	return py_big_math ( m, how, a, b, out, handled );
}

bool script::py_big_unary ( machine& m, op how, const value& one, value& out ) {
	bool negative = false;
	limbs digits;

	whole_parts ( one, negative, digits );

	if ( how == op::NEGATE ) {
		out = make_big ( *m.memory, !negative && !digits.empty ( ), digits );

		return true;
	}

	if ( how == op::BIT_NOT ) {
		limbs one_limb;
		limbs made;
		bool made_negative = false;

		one_limb.push ( 1 );
		big_signed_add ( !negative && !digits.empty ( ), digits, true, one_limb, made_negative, made );
		out = make_big ( *m.memory, made_negative, made );

		return true;
	}

	out = make_big ( *m.memory, negative, digits );

	return true;
}