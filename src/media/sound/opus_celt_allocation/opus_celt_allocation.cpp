#include "media/sound/opus_celt_allocation/opus_celt_allocation.h"
#include "media/sound/opus_celt_tables/opus_celt_tables.h"
#include "base/math/math.h"

int32_t media::celt_pulse_count ( int32_t level ) {
	return level < 8 ? level : ( 8 + ( level & 7 ) ) << ( ( level >> 3 ) - 1 );
}

const uint8_t* media::celt_pulse_cache ( int32_t band, int32_t lm ) {
	return celt_cache_bits + celt_cache_index [ ( lm + 1 ) * celt_band_count + band ];
}

int32_t media::celt_bits_to_pulses ( int32_t band, int32_t lm, int32_t bits ) {
	const uint8_t* cache = celt_pulse_cache ( band, lm );
	int32_t low = 0;
	int32_t high = cache [ 0 ];

	bits--;

	for ( int32_t i = 0; i < 6; i++ ) {
		int32_t middle = ( low + high + 1 ) >> 1;

		if ( static_cast < int32_t > ( cache [ middle ] ) >= bits )
			high = middle;
		else
			low = middle;
	}

	int32_t below = low == 0 ? -1 : static_cast < int32_t > ( cache [ low ] );

	return bits - below <= static_cast < int32_t > ( cache [ high ] ) - bits ? low : high;
}

int32_t media::celt_pulses_to_bits ( int32_t band, int32_t lm, int32_t pulses ) {
	return pulses == 0 ? 0 : celt_pulse_cache ( band, lm ) [ pulses ] + 1;
}

void media::celt_caps ( int32_t* cap, int32_t lm, int32_t channels ) {
	for ( int32_t i = 0; i < celt_band_count; i++ ) {
		int32_t n = ( celt_bands [ i + 1 ] - celt_bands [ i ] ) << lm;

		cap [ i ] = ( celt_cache_caps [ celt_band_count * ( 2 * lm + channels - 1 ) + i ] + 64 ) * channels * n >> 2;
	}
}

media::celt_allocation_result media::celt_allocate ( opus_range& from, int32_t start, int32_t end, const int32_t* offsets, const int32_t* cap, int32_t trim, int32_t total, int32_t* pulses, int32_t* fine, int32_t* priority, int32_t channels, int32_t lm ) {
	celt_allocation_result result;
	int32_t bits1 [ celt_band_count ] = { };
	int32_t bits2 [ celt_band_count ] = { };
	int32_t threshold [ celt_band_count ] = { };
	int32_t trim_offset [ celt_band_count ] = { };
	int32_t resolution = opus_bit_resolution;

	total = base::most ( total, 0 );

	int32_t skip_start = start;
	int32_t skip_reserve = total >= 1 << resolution ? 1 << resolution : 0;

	total -= skip_reserve;

	int32_t intensity_reserve = 0;
	int32_t dual_reserve = 0;

	if ( channels == 2 ) {
		intensity_reserve = celt_log2_frac [ end - start ];

		if ( intensity_reserve > total )
			intensity_reserve = 0;
		else {
			total -= intensity_reserve;
			dual_reserve = total >= 1 << resolution ? 1 << resolution : 0;
			total -= dual_reserve;
		}
	}

	for ( int32_t j = start; j < end; j++ ) {
		int32_t width = celt_bands [ j + 1 ] - celt_bands [ j ];

		threshold [ j ] = base::most ( channels << resolution, ( 3 * width << lm << resolution ) >> 4 );
		trim_offset [ j ] = channels * width * ( trim - 5 - lm ) * ( end - j - 1 ) * ( 1 << ( lm + resolution ) ) >> 6;

		if ( width << lm == 1 )
			trim_offset [ j ] -= channels << resolution;
	}

	int32_t low = 1;
	int32_t high = celt_alloc_vectors - 1;

	do {
		bool done = false;
		int32_t sum = 0;
		int32_t middle = ( low + high ) >> 1;

		for ( int32_t j = end; j-- > start; ) {
			int32_t width = celt_bands [ j + 1 ] - celt_bands [ j ];
			int32_t bits = channels * width * celt_allocation [ middle * celt_band_count + j ] << lm >> 2;

			if ( bits > 0 )
				bits = base::most ( 0, bits + trim_offset [ j ] );

			bits += offsets [ j ];

			if ( bits >= threshold [ j ] || done ) {
				done = true;
				sum += base::least ( bits, cap [ j ] );
			}
			else if ( bits >= channels << resolution )
				sum += channels << resolution;
		}

		if ( sum > total )
			high = middle - 1;
		else
			low = middle + 1;
	} while ( low <= high );

	high = low--;

	for ( int32_t j = start; j < end; j++ ) {
		int32_t width = celt_bands [ j + 1 ] - celt_bands [ j ];
		int32_t first = channels * width * celt_allocation [ low * celt_band_count + j ] << lm >> 2;
		int32_t second = high >= celt_alloc_vectors ? cap [ j ] : channels * width * celt_allocation [ high * celt_band_count + j ] << lm >> 2;

		if ( first > 0 )
			first = base::most ( 0, first + trim_offset [ j ] );

		if ( second > 0 )
			second = base::most ( 0, second + trim_offset [ j ] );

		if ( low > 0 )
			first += offsets [ j ];

		second += offsets [ j ];

		if ( offsets [ j ] > 0 )
			skip_start = j;

		second = base::most ( 0, second - first );
		bits1 [ j ] = first;
		bits2 [ j ] = second;
	}

	int32_t floor_bits = channels << resolution;
	bool stereo = channels > 1;
	int32_t log_m = lm << resolution;

	low = 0;
	high = 1 << 6;

	for ( int32_t i = 0; i < 6; i++ ) {
		int32_t middle = ( low + high ) >> 1;
		int32_t sum = 0;
		bool done = false;

		for ( int32_t j = end; j-- > start; ) {
			int32_t value = bits1 [ j ] + ( middle * bits2 [ j ] >> 6 );

			if ( value >= threshold [ j ] || done ) {
				done = true;
				sum += base::least ( value, cap [ j ] );
			}
			else if ( value >= floor_bits )
				sum += floor_bits;
		}

		if ( sum > total )
			high = middle;
		else
			low = middle;
	}

	int32_t sum = 0;
	bool done = false;

	for ( int32_t j = end; j-- > start; ) {
		int32_t value = bits1 [ j ] + ( low * bits2 [ j ] >> 6 );

		if ( value < threshold [ j ] && !done )
			value = value >= floor_bits ? floor_bits : 0;
		else
			done = true;

		value = base::least ( value, cap [ j ] );
		pulses [ j ] = value;
		sum += value;
	}

	int32_t coded = end;

	for ( ;; coded-- ) {
		int32_t j = coded - 1;

		if ( j <= skip_start ) {
			total += skip_reserve;
			break;
		}

		int32_t left = total - sum;
		int32_t span = celt_bands [ coded ] - celt_bands [ start ];
		int32_t per = left / span;

		left -= span * per;

		int32_t remainder = base::most ( left - ( celt_bands [ j ] - celt_bands [ start ] ), 0 );
		int32_t band_width = celt_bands [ coded ] - celt_bands [ j ];
		int32_t band_bits = pulses [ j ] + per * band_width + remainder;

		if ( band_bits >= base::most ( threshold [ j ], floor_bits + ( 1 << resolution ) ) ) {
			if ( opus_range_bit ( from, 1 ) )
				break;

			sum += 1 << resolution;
			band_bits -= 1 << resolution;
		}

		sum -= pulses [ j ] + intensity_reserve;

		if ( intensity_reserve > 0 )
			intensity_reserve = celt_log2_frac [ j - start ];

		sum += intensity_reserve;

		if ( band_bits >= floor_bits ) {
			sum += floor_bits;
			pulses [ j ] = floor_bits;
		}
		else
			pulses [ j ] = 0;
	}

	if ( intensity_reserve > 0 )
		result.intensity = start + static_cast < int32_t > ( opus_range_uint ( from, static_cast < uint32_t > ( coded + 1 - start ) ) );
	else
		result.intensity = 0;

	if ( result.intensity <= start ) {
		total += dual_reserve;
		dual_reserve = 0;
	}

	result.dual_stereo = dual_reserve > 0 ? opus_range_bit ( from, 1 ) : 0;

	int32_t left = total - sum;
	int32_t span = celt_bands [ coded ] - celt_bands [ start ];
	int32_t per = left / span;

	left -= span * per;

	for ( int32_t j = start; j < coded; j++ )
		pulses [ j ] += per * ( celt_bands [ j + 1 ] - celt_bands [ j ] );

	for ( int32_t j = start; j < coded; j++ ) {
		int32_t extra = base::least ( left, static_cast < int32_t > ( celt_bands [ j + 1 ] - celt_bands [ j ] ) );

		pulses [ j ] += extra;
		left -= extra;
	}

	int32_t balance = 0;
	int32_t j = start;

	for ( ; j < coded; j++ ) {
		int32_t width = celt_bands [ j + 1 ] - celt_bands [ j ];
		int32_t n = width << lm;
		int32_t bit = pulses [ j ] + balance;
		int32_t excess = 0;

		if ( n > 1 ) {
			excess = base::most ( bit - cap [ j ], 0 );
			pulses [ j ] = bit - excess;

			int32_t den = channels * n + ( ( channels == 2 && n > 2 && !result.dual_stereo && j < result.intensity ) ? 1 : 0 );
			int32_t spread = den * ( celt_log_n [ j ] + log_m );
			int32_t offset = ( spread >> 1 ) - den * 21;

			if ( n == 2 )
				offset += den << resolution >> 2;

			if ( pulses [ j ] + offset < den * 2 << resolution )
				offset += spread >> 2;
			else if ( pulses [ j ] + offset < den * 3 << resolution )
				offset += spread >> 3;

			fine [ j ] = base::most ( 0, pulses [ j ] + offset + ( den << ( resolution - 1 ) ) );
			fine [ j ] = ( fine [ j ] / den ) >> resolution;

			if ( channels * fine [ j ] > ( pulses [ j ] >> resolution ) )
				fine [ j ] = pulses [ j ] >> ( stereo ? 1 : 0 ) >> resolution;

			fine [ j ] = base::least ( fine [ j ], 8 );
			priority [ j ] = fine [ j ] * ( den << resolution ) >= pulses [ j ] + offset ? 1 : 0;
			pulses [ j ] -= channels * fine [ j ] << resolution;
		}
		else {
			excess = base::most ( 0, bit - ( channels << resolution ) );
			pulses [ j ] = bit - excess;
			fine [ j ] = 0;
			priority [ j ] = 1;
		}

		if ( excess > 0 ) {
			int32_t extra_fine = base::least ( excess >> ( ( stereo ? 1 : 0 ) + resolution ), 8 - fine [ j ] );

			fine [ j ] += extra_fine;

			int32_t extra_bits = extra_fine * channels << resolution;

			priority [ j ] = extra_bits >= excess - balance ? 1 : 0;
			excess -= extra_bits;
		}

		balance = excess;
	}

	result.balance = balance;

	for ( ; j < end; j++ ) {
		fine [ j ] = pulses [ j ] >> ( stereo ? 1 : 0 ) >> resolution;
		pulses [ j ] = 0;
		priority [ j ] = fine [ j ] < 1 ? 1 : 0;
	}

	result.coded_bands = coded;

	return result;
}