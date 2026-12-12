#include "base/bits/bits.h"

uint32_t base::bits_peek ( const bits_in& from, int32_t count ) {
	uint64_t window = 0;
	int64_t byte = from.at >> 3;

	if ( count <= 0 )
		return 0;

	for ( int32_t i = 0; i < 8; i++ )
		window = window << 8 | ( byte + i >= 0 && byte + i < from.size ? from.data [ byte + i ] : 0 );

	window <<= from.at & 7;

	return static_cast < uint32_t > ( window >> ( 64 - count ) );
}

uint32_t base::bits_take ( bits_in& from, int32_t count ) {
	uint32_t value = bits_peek ( from, count );

	bits_skip ( from, count );

	return value;
}

void base::bits_skip ( bits_in& from, int32_t count ) {
	from.at += count;

	if ( from.at > from.size * 8 )
		from.failed = true;
}

void base::bits_put ( bits_out& into, uint32_t value, int32_t count ) {
	if ( count <= 0 )
		return;

	if ( count > 24 ) {
		bits_put ( into, value >> 16, count - 16 );
		bits_put ( into, value & 0xFFFF, 16 );

		return;
	}

	into.held = into.held << count | ( value & ( ( 1u << count ) - 1 ) );
	into.count += count;

	while ( into.count >= 8 ) {
		into.out->push ( static_cast < uint8_t > ( into.held >> ( into.count - 8 ) ) );
		into.count -= 8;
	}

	into.held &= ( 1ull << into.count ) - 1;
}

void base::bits_zeros ( bits_out& into, int32_t count ) {
	while ( count > 0 ) {
		int32_t part = count < 24 ? count : 24;

		bits_put ( into, 0, part );
		count -= part;
	}
}

void base::bits_align ( bits_out& into ) {
	if ( into.count > 0 )
		bits_put ( into, 0, 8 - into.count );
}

int64_t base::bits_written ( const bits_out& into ) {
	return static_cast < int64_t > ( into.out->count ( ) ) * 8 + into.count;
}