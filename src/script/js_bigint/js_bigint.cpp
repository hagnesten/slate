#include "script/js_bigint/js_bigint.h"
#include "script/js_builtins/js_builtins.h"
#include "script/py_bigint/py_bigint.h"
#include "base/bigint/bigint.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

script::value script::js_big_make ( heap& memory, bool negative, const limbs& digits ) {
	limbs trimmed = digits;
	value made;

	base::big_trim ( trimmed );

	bool zero = trimmed.empty ( ) || ( trimmed.count ( ) == 1 && trimmed [ 0 ] == 0 );

	made.type = kind::BIG;
	made.flag = negative && !zero;
	made.ref = heap_new ( memory, kind::BIG );
	made.ref->digits = trimmed;

	return made;
}

script::value script::js_big_from_bits ( heap& memory, uint64_t bits, bool is_signed ) {
	bool negative = is_signed && ( bits >> 63 ) != 0;
	uint64_t size = negative ? 0ull - bits : bits;
	limbs digits;

	digits.push ( static_cast < uint32_t > ( size & 0xffffffffull ) );
	digits.push ( static_cast < uint32_t > ( size >> 32 ) );

	return js_big_make ( memory, negative, digits );
}

uint64_t script::js_big_bits ( const value& one ) {
	if ( one.type == kind::INT )
		return static_cast < uint64_t > ( one.whole );

	if ( one.type != kind::BIG )
		return 0;

	uint64_t low = one.ref->digits.count ( ) > 0 ? one.ref->digits [ 0 ] : 0;
	uint64_t high = one.ref->digits.count ( ) > 1 ? one.ref->digits [ 1 ] : 0;
	uint64_t size = ( high << 32 ) | low;

	return one.flag ? 0ull - size : size;
}

script::value script::js_big_value ( heap& memory, const value& one ) {
	if ( one.type == kind::BIG )
		return one;

	bool negative = false;
	limbs digits;

	whole_parts ( one, negative, digits );

	return js_big_make ( memory, negative, digits );
}

bool script::js_big_from ( machine& m, const value& one, value& out ) {
	if ( one.type == kind::BIG ) {
		out = one;

		return true;
	}

	if ( one.type == kind::INT || one.type == kind::BOOL ) {
		out = js_big_value ( *m.memory, one );

		return true;
	}

	if ( one.type == kind::REAL ) {
		bool negative = false;
		limbs digits;

		if ( one.real != one.real || one.real != base::floor_wide ( one.real ) || !base::big_from_real ( one.real, negative, digits ) ) {
			base::writer text;

			text.add ( "The number " );
			base::write_number_script ( text, one.real );
			text.add ( " cannot be converted to a BigInt because it is not an integer" );

			return vm_raise ( m, "RangeError", text.get ( ) );
		}

		out = js_big_make ( *m.memory, negative, digits );

		return true;
	}

	if ( one.type == kind::TEXT ) {
		const char* text = one.ref->text.get ( ) ? one.ref->text.get ( ) : "";
		int32_t start = 0;
		int32_t end = one.ref->text.size;

		while ( start < end && ( text [ start ] == ' ' || text [ start ] == '\t' || text [ start ] == '\n' ) )
			start++;

		while ( end > start && ( text [ end - 1 ] == ' ' || text [ end - 1 ] == '\t' || text [ end - 1 ] == '\n' ) )
			end--;

		base::text trimmed ( text + start, end - start );
		const char* digits_text = trimmed.get ( ) ? trimmed.get ( ) : "";
		int32_t radix = 10;
		bool negative = false;
		limbs digits;

		if ( digits_text [ 0 ] == '0' && ( digits_text [ 1 ] == 'x' || digits_text [ 1 ] == 'X' ) ) {
			radix = 16;
			digits_text += 2;
		} else if ( digits_text [ 0 ] == '0' && ( digits_text [ 1 ] == 'o' || digits_text [ 1 ] == 'O' ) ) {
			radix = 8;
			digits_text += 2;
		} else if ( digits_text [ 0 ] == '0' && ( digits_text [ 1 ] == 'b' || digits_text [ 1 ] == 'B' ) ) {
			radix = 2;
			digits_text += 2;
		}

		if ( end == start ) {
			out = js_big_make ( *m.memory, false, digits );

			return true;
		}

		if ( !base::big_parse ( digits_text, radix, negative, digits ) || ( radix != 10 && negative ) ) {
			base::writer message;

			message.add ( "Cannot convert " ).add ( text ).add ( " to a BigInt" );

			return vm_raise ( m, "SyntaxError", message.get ( ) );
		}

		out = js_big_make ( *m.memory, negative, digits );

		return true;
	}

	base::writer message;

	message.add ( "Cannot convert " );
	js_string ( m, one, message );
	message.add ( " to a BigInt" );

	return vm_raise ( m, "TypeError", message.get ( ) );
}

bool script::js_big_order ( const value& a, const value& b, int32_t& order ) {
	bool a_whole = a.type == kind::BIG || a.type == kind::INT || a.type == kind::BOOL;
	bool b_whole = b.type == kind::BIG || b.type == kind::INT || b.type == kind::BOOL;

	if ( a_whole && b_whole ) {
		bool an = false;
		bool bn = false;
		limbs ad;
		limbs bd;

		whole_parts ( a, an, ad );
		whole_parts ( b, bn, bd );
		order = py_big_order ( an, ad, bn, bd );

		return true;
	}

	if ( a_whole && b.type == kind::REAL ) {
		if ( b.real != b.real )
			return false;

		order = py_big_real_order ( a.type == kind::BOOL ? make_int ( a.flag ? 1 : 0 ) : a, b.real );

		return true;
	}

	if ( a.type == kind::REAL && b_whole ) {
		if ( a.real != a.real )
			return false;

		order = -py_big_real_order ( b.type == kind::BOOL ? make_int ( b.flag ? 1 : 0 ) : b, a.real );

		return true;
	}

	if ( ( a_whole && b.type == kind::TEXT ) || ( a.type == kind::TEXT && b_whole ) ) {
		const value& text = a.type == kind::TEXT ? a : b;
		bool negative = false;
		limbs digits;

		if ( !base::big_parse ( text.ref->text.get ( ) ? text.ref->text.get ( ) : "0", 10, negative, digits ) )
			return false;

		bool wn = false;
		limbs wd;

		whole_parts ( a.type == kind::TEXT ? b : a, wn, wd );
		order = py_big_order ( wn, wd, negative, digits );

		if ( a.type == kind::TEXT )
			order = -order;

		return true;
	}

	return false;
}

bool script::js_big_unary ( machine& m, op how, const value& one, value& out ) {
	bool negative = false;
	limbs digits;

	whole_parts ( one, negative, digits );

	if ( how == op::NEGATE ) {
		out = js_big_make ( *m.memory, !negative, digits );

		return true;
	}

	if ( how == op::BIT_NOT ) {
		limbs unit;
		bool made_negative = false;
		limbs made;

		unit.push ( 1 );
		base::big_signed_add ( negative, digits, false, unit, made_negative, made );
		out = js_big_make ( *m.memory, !made_negative, made );

		return true;
	}

	return vm_raise ( m, "TypeError", "Cannot convert a BigInt value to a number" );
}

bool script::js_big_binary ( machine& m, op how, const value& a, const value& b, value& out ) {
	if ( how == op::LESS || how == op::LESS_EQUAL || how == op::GREATER || how == op::GREATER_EQUAL ) {
		int32_t order = 0;

		if ( !js_big_order ( a, b, order ) ) {
			out = make_bool ( false );

			return true;
		}

		out = make_bool ( how == op::LESS ? order < 0 : how == op::LESS_EQUAL ? order <= 0 : how == op::GREATER ? order > 0 : order >= 0 );

		return true;
	}

	if ( how == op::UNSIGNED_SHIFT )
		return vm_raise ( m, "TypeError", "BigInts have no unsigned right shift, use >> instead" );

	bool a_big = a.type == kind::BIG || ( a.type == kind::INT && a.flag );
	bool b_big = b.type == kind::BIG || ( b.type == kind::INT && b.flag );

	if ( !a_big || !b_big )
		return vm_raise ( m, "TypeError", "Cannot mix BigInt and other types, use explicit conversions" );

	bool an = false;
	bool bn = false;
	limbs ad;
	limbs bd;
	bool negative = false;
	limbs made;

	whole_parts ( a, an, ad );
	whole_parts ( b, bn, bd );
	base::big_trim ( bd );

	bool b_zero = bd.empty ( ) || ( bd.count ( ) == 1 && bd [ 0 ] == 0 );

	switch ( how ) {
		case op::ADD:
		case op::SUBTRACT:
			base::big_signed_add ( an, ad, how == op::SUBTRACT ? !bn : bn, bd, negative, made );
			break;
		case op::MULTIPLY:
			base::big_multiply ( ad, bd, made );
			negative = an != bn;
			break;
		case op::DIVIDE:
		case op::REMAINDER: {
			if ( b_zero )
				return vm_raise ( m, "RangeError", "Division by zero" );

			limbs remainder;

			base::big_divide ( ad, bd, made, remainder );

			if ( how == op::REMAINDER )
				made = remainder;

			negative = how == op::REMAINDER ? an : an != bn;
			break;
		}
		case op::POWER: {
			int64_t exponent = 0;

			if ( bn )
				return vm_raise ( m, "RangeError", "Exponent must be non-negative" );

			if ( !base::big_fits_whole ( false, bd, exponent ) || exponent > 10000000 )
				return vm_raise ( m, "RangeError", "Maximum BigInt size exceeded" );

			limbs square = ad;

			made.push ( 1 );

			while ( exponent > 0 ) {
				if ( exponent & 1 ) {
					limbs next;

					base::big_multiply ( made, square, next );
					made = next;
				}

				exponent >>= 1;

				if ( exponent > 0 ) {
					limbs next;

					base::big_multiply ( square, square, next );
					square = next;
				}
			}

			negative = an && ( base::big_bit ( bd, 0 ) );
			break;
		}
		case op::BIT_AND:
		case op::BIT_OR:
		case op::BIT_XOR: {
			value bits;

			if ( !py_big_bits ( m, how, an, ad, bn, bd, bits ) )
				return false;

			out = js_big_value ( *m.memory, bits );

			return true;
		}
		case op::SHIFT_LEFT:
		case op::SHIFT_RIGHT: {
			int64_t count = 0;

			if ( !base::big_fits_whole ( bn, bd, count ) || count > 100000000 || count < -100000000 )
				return vm_raise ( m, "RangeError", "Maximum BigInt size exceeded" );

			bool left = ( how == op::SHIFT_LEFT ) == ( count >= 0 );
			int64_t bits = count < 0 ? -count : count;

			if ( left ) {
				base::big_shift_left ( ad, bits, made );
				negative = an;
			} else if ( !an ) {
				base::big_shift_right ( ad, bits, made );
			} else {
				limbs unit;
				limbs less;
				limbs shifted;
				bool ignored = false;

				unit.push ( 1 );
				base::big_signed_add ( false, ad, true, unit, ignored, less );
				base::big_shift_right ( less, bits, shifted );
				base::big_add ( shifted, unit, made );
				negative = true;
			}

			break;
		}
		default:
			return vm_fail ( m, "unknown BigInt operator" );
	}

	out = js_big_make ( *m.memory, negative, made );

	return true;
}

void script::js_big_text ( const value& one, int32_t radix, base::writer& out ) {
	bool negative = false;
	limbs digits;

	whole_parts ( one, negative, digits );

	if ( radix == 10 || radix < 2 || radix > 36 ) {
		base::big_write ( negative, digits, out );

		return;
	}

	base::list < char > reversed;
	const char* letters = "0123456789abcdefghijklmnopqrstuvwxyz";

	base::big_trim ( digits );

	while ( !digits.empty ( ) && !( digits.count ( ) == 1 && digits [ 0 ] == 0 ) ) {
		limbs quotient;
		uint32_t rest = base::big_divide_small ( digits, static_cast < uint32_t > ( radix ), quotient );

		reversed.push ( letters [ rest ] );
		base::big_trim ( quotient );
		digits = quotient;
	}

	if ( reversed.empty ( ) )
		reversed.push ( '0' );

	if ( negative )
		out.letter ( '-' );

	for ( int32_t i = reversed.count ( ) - 1; i >= 0; i-- )
		out.letter ( reversed [ i ] );
}