#pragma once

#include "script/vm/vm.h"

namespace script {
	constexpr int64_t py_big_bit_limit = 64ll * 1024ll * 1024ll;

	int32_t py_big_order ( bool a_negative, const limbs& a, bool b_negative, const limbs& b );

	bool py_big_power ( machine& m, bool negative, const limbs& a, int64_t exponent, value& out );

	bool py_big_bits ( machine& m, op how, bool a_negative, const limbs& a, bool b_negative, const limbs& b, value& out );

	bool py_big_divide ( machine& m, op how, bool a_negative, const limbs& a, bool b_negative, const limbs& b, value& out );

	bool py_big_math ( machine& m, op how, const value& a, const value& b, value& out, bool& handled );

	int32_t py_big_real_order ( const value& whole, double real );

	bool py_big_real ( machine& m, const value& one, double& out );

	bool py_big_binary ( machine& m, op how, const value& a, const value& b, value& out, bool& handled );

	bool py_big_unary ( machine& m, op how, const value& one, value& out );
}