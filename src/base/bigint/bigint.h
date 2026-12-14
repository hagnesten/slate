#pragma once

#include "base/list/list.h"
#include "base/writer/writer.h"

namespace base {
	using limbs = list < uint32_t >;

	void big_trim ( limbs& a );

	void big_from_whole ( int64_t whole, bool& negative, limbs& out );

	bool big_fits_whole ( bool negative, const limbs& a, int64_t& out );

	int32_t big_compare ( const limbs& a, const limbs& b );

	void big_add ( const limbs& a, const limbs& b, limbs& out );

	void big_subtract ( const limbs& a, const limbs& b, limbs& out );

	void big_multiply ( const limbs& a, const limbs& b, limbs& out );

	uint32_t big_divide_small ( const limbs& a, uint32_t divisor, limbs& quotient );

	void big_divide ( const limbs& a, const limbs& b, limbs& quotient, limbs& remainder );

	void big_shift_left ( const limbs& a, int64_t bits, limbs& out );

	void big_shift_right ( const limbs& a, int64_t bits, limbs& out );

	void big_signed_add ( bool a_negative, const limbs& a, bool b_negative, const limbs& b, bool& negative, limbs& out );

	void big_twos ( bool negative, const limbs& a, int32_t size, limbs& out );

	void big_from_twos ( const limbs& twos, bool& negative, limbs& out );

	int64_t big_bit_length ( const limbs& a );

	bool big_bit ( const limbs& a, int64_t bit );

	bool big_any_below ( const limbs& a, int64_t bit );

	void big_power_ten ( int64_t power, limbs& out );

	double big_scale_two ( double value, int64_t power );

	double big_scaled_real ( const limbs& a, bool sticky, int64_t power );

	double big_to_real ( bool negative, const limbs& a );

	bool big_from_real ( double real, bool& negative, limbs& out );

	double big_decimal_real ( const char* digits, int32_t count, int64_t exponent );

	uint64_t big_real_digits ( double value, int32_t count, int32_t exponent );

	void big_write ( bool negative, const limbs& a, writer& out );

	bool big_parse ( const char* digits, int32_t radix, bool& negative, limbs& out );
}