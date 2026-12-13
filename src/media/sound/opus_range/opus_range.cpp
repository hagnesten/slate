#include "media/sound/opus_range/opus_range.h"

int32_t media::opus_log2 ( uint32_t value ) {
	int32_t bits = 0;

	while ( value ) {
		bits++;
		value >>= 1;
	}

	return bits;
}

int32_t media::opus_range_byte ( opus_range& from ) {
	return from.offset < from.storage ? from.data [ from.offset++ ] : 0;
}

void media::opus_range_normalize ( opus_range& from ) {
	while ( from.range <= ( 1u << 23 ) ) {
		from.total_bits += 8;
		from.range <<= 8;

		int32_t symbol = from.remainder;

		from.remainder = opus_range_byte ( from );
		symbol = ( ( symbol << 8 ) | from.remainder ) >> 1;
		from.value = ( ( from.value << 8 ) + ( 255u & ~static_cast < uint32_t > ( symbol ) ) ) & ( ( 1u << 31 ) - 1u );
	}
}

void media::opus_range_start ( opus_range& into, const uint8_t* data, uint32_t size ) {
	into = opus_range { };
	into.data = data;
	into.storage = size;
	into.total_bits = 33 - 24;
	into.range = 1u << 7;
	into.remainder = opus_range_byte ( into );
	into.value = into.range - 1u - static_cast < uint32_t > ( into.remainder >> 1 );
	opus_range_normalize ( into );
}

uint32_t media::opus_range_decode ( opus_range& from, uint32_t total ) {
	from.ext = from.range / total;

	uint32_t s = from.value / from.ext;

	return total - ( s + 1 < total ? s + 1 : total );
}

uint32_t media::opus_range_decode_bin ( opus_range& from, int32_t bits ) {
	from.ext = from.range >> bits;

	uint32_t s = from.value / from.ext;
	uint32_t total = 1u << bits;

	return total - ( s + 1 < total ? s + 1 : total );
}

void media::opus_range_update ( opus_range& from, uint32_t low, uint32_t high, uint32_t total ) {
	uint32_t s = from.ext * ( total - high );

	from.value -= s;
	from.range = low > 0 ? from.ext * ( high - low ) : from.range - s;
	opus_range_normalize ( from );
}

int32_t media::opus_range_bit ( opus_range& from, int32_t log_probability ) {
	uint32_t r = from.range;
	uint32_t d = from.value;
	uint32_t s = r >> log_probability;
	int32_t bit = d < s ? 1 : 0;

	if ( !bit )
		from.value = d - s;

	from.range = bit ? s : r - s;
	opus_range_normalize ( from );

	return bit;
}

int32_t media::opus_range_icdf ( opus_range& from, const uint8_t* icdf, int32_t total_bits ) {
	uint32_t s = from.range;
	uint32_t d = from.value;
	uint32_t r = s >> total_bits;
	uint32_t t = s;
	int32_t symbol = -1;

	do {
		t = s;
		s = r * icdf [ ++symbol ];
	} while ( d < s );

	from.value = d - s;
	from.range = t - s;
	opus_range_normalize ( from );

	return symbol;
}

uint32_t media::opus_range_uint ( opus_range& from, uint32_t total ) {
	total--;

	int32_t bits = opus_log2 ( total );

	if ( bits > 8 ) {
		bits -= 8;

		uint32_t top = ( total >> bits ) + 1;
		uint32_t s = opus_range_decode ( from, top );

		opus_range_update ( from, s, s + 1, top );

		uint32_t value = ( s << bits ) | opus_range_bits ( from, bits );

		if ( value <= total )
			return value;

		from.error = true;

		return total;
	}

	total++;

	uint32_t s = opus_range_decode ( from, total );

	opus_range_update ( from, s, s + 1, total );

	return s;
}

uint32_t media::opus_range_bits ( opus_range& from, int32_t count ) {
	uint32_t window = from.end_window;
	int32_t available = from.end_bits;

	if ( available < count ) {
		do {
			uint32_t byte = from.end_offset < from.storage ? from.data [ from.storage - ++from.end_offset ] : 0u;

			window |= byte << available;
			available += 8;
		} while ( available <= 32 - 8 );
	}

	uint32_t value = count >= 32 ? window : window & ( ( 1u << count ) - 1u );

	window = count >= 32 ? 0u : window >> count;
	available -= count;
	from.end_window = window;
	from.end_bits = available;
	from.total_bits += count;

	return value;
}

int32_t media::opus_range_tell ( const opus_range& from ) {
	return from.total_bits - opus_log2 ( from.range );
}

uint32_t media::opus_range_tell_frac ( const opus_range& from ) {
	uint32_t bits = static_cast < uint32_t > ( from.total_bits ) << opus_bit_resolution;
	int32_t length = opus_log2 ( from.range );
	uint32_t r = from.range >> ( length - 16 );

	for ( int32_t i = opus_bit_resolution; i-- > 0; ) {
		r = r * r >> 15;

		int32_t b = static_cast < int32_t > ( r >> 16 );

		length = length << 1 | b;
		r >>= b;
	}

	return bits - static_cast < uint32_t > ( length );
}