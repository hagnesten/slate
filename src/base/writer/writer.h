#pragma once

#include "base/list/list.h"

namespace base {
	struct writer {
		list < char > chars;
		bool sealed = false;

		writer& add ( const char* value );

		writer& add ( const char* value, int32_t count );

		writer& letter ( char value );

		writer& number ( int64_t value );

		writer& hex ( uint64_t value, int32_t digits );

		writer& fixed ( double value, int32_t decimals );

		writer& padded ( int64_t value, int32_t digits );

		void clear ( );

		int32_t size ( ) const;

		const char* get ( );
	};

	void write_digits ( writer& out, uint64_t digits, int32_t count, int32_t exponent, bool scientific );

	void write_shortest ( writer& out, double value );

	void shortest_digits ( double value, uint64_t& digits, int32_t& count, int32_t& exponent );

	void write_number_script ( writer& out, double value );

	void write_quoted ( writer& out, const char* text );

	void write_quoted_single ( writer& out, const char* text );

	void write_exact ( writer& out, double value, int32_t& point );

	void write_fixed_exact ( writer& out, double value, int32_t places, bool even = false );

	void write_radix ( writer& out, double value, int32_t radix );

	void write_scientific_exact ( writer& out, double value, int32_t places, bool even, char letter );

	double round_decimal ( double value, int64_t places, bool even = true );

	void significant_digits ( double value, int32_t keep, writer& out, int32_t& exponent );

	void write_precision ( writer& out, double value, int32_t precision );

	void write_exponential ( writer& out, double value, int32_t fraction );
}