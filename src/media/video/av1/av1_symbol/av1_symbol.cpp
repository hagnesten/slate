#include "media/video/av1/av1_symbol/av1_symbol.h"

uint32_t media::av1_symbol_bits ( av1_symbols& from, int32_t count ) {
	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {
		int64_t byte = from.at >> 3;
		uint32_t bit = byte < from.size ? from.data [ byte ] >> ( 7 - ( from.at & 7 ) ) & 1 : 0;

		value = value << 1 | bit;
		from.at++;
	}

	return value;
}

void media::av1_symbol_start ( av1_symbols& from, const uint8_t* data, int64_t size, bool adapt ) {
	from.data = data;
	from.size = size;
	from.at = 0;
	from.adapt = adapt;

	int32_t count = size * 8 < 15 ? static_cast < int32_t > ( size * 8 ) : 15;
	uint32_t buffer = av1_symbol_bits ( from, count );
	uint32_t padded = buffer << ( 15 - count );

	from.value = ( ( 1u << 15 ) - 1 ) ^ padded;
	from.range = 1u << 15;
	from.max_bits = size * 8 - 15;
}

int32_t media::av1_symbol ( av1_symbols& from, uint16_t* cdf, int32_t count ) {
	uint32_t current = from.range;
	uint32_t previous = 0;
	int32_t symbol = -1;

	do {
		symbol++;
		previous = current;

		uint32_t f = ( 1u << 15 ) - cdf [ symbol ];

		current = ( ( from.range >> 8 ) * ( f >> 6 ) ) >> 1;
		current += 4 * static_cast < uint32_t > ( count - symbol - 1 );
	} while ( from.value < current );

	from.range = previous - current;
	from.value -= current;

	int32_t bits = 0;

	while ( ( from.range << bits ) < ( 1u << 15 ) )
		bits++;

	from.range <<= bits;

	int64_t available = from.max_bits > 0 ? from.max_bits : 0;
	int32_t taken = bits < available ? bits : static_cast < int32_t > ( available );
	uint32_t fresh = av1_symbol_bits ( from, taken );
	uint32_t padded = fresh << ( bits - taken );

	from.value = padded ^ ( ( ( from.value + 1 ) << bits ) - 1 );
	from.max_bits -= bits;

	if ( from.adapt && cdf != nullptr ) {
		int32_t log2 = 0;

		while ( ( 2 << log2 ) <= count )
			log2++;

		int32_t rate = 3 + ( cdf [ count ] > 15 ) + ( cdf [ count ] > 31 ) + ( log2 < 2 ? log2 : 2 );
		uint32_t target = 0;

		for ( int32_t i = 0; i < count - 1; i++ ) {
			if ( i == symbol )
				target = 1u << 15;

			if ( target < cdf [ i ] )
				cdf [ i ] = static_cast < uint16_t > ( cdf [ i ] - ( ( cdf [ i ] - target ) >> rate ) );
			else
				cdf [ i ] = static_cast < uint16_t > ( cdf [ i ] + ( ( target - cdf [ i ] ) >> rate ) );
		}

		cdf [ count ] = static_cast < uint16_t > ( cdf [ count ] + ( cdf [ count ] < 32 ) );
	}

	return symbol;
}

int32_t media::av1_bool ( av1_symbols& from ) {
	uint16_t cdf [ 3 ] = { 1 << 14, 1 << 15, 0 };
	bool adapt = from.adapt;

	from.adapt = false;

	int32_t bit = av1_symbol ( from, cdf, 2 );

	from.adapt = adapt;

	return bit;
}

int32_t media::av1_literal ( av1_symbols& from, int32_t count ) {
	int32_t value = 0;

	for ( int32_t i = 0; i < count; i++ )
		value = 2 * value + av1_bool ( from );

	return value;
}