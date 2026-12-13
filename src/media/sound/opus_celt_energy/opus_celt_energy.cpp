#include "media/sound/opus_celt_energy/opus_celt_energy.h"
#include "media/sound/opus_celt_tables/opus_celt_tables.h"

int32_t media::celt_laplace ( opus_range& from, uint32_t frequency, int32_t decay ) {
	int32_t value = 0;
	uint32_t low = 0;
	uint32_t mark = opus_range_decode_bin ( from, 15 );

	if ( mark >= frequency ) {
		value++;
		low = frequency;
		frequency = ( ( 32768u - 32u - frequency ) * static_cast < uint32_t > ( 16384 - decay ) >> 15 ) + 1u;

		while ( frequency > 1u && mark >= low + 2u * frequency ) {
			frequency *= 2u;
			low += frequency;
			frequency = ( ( frequency - 2u ) * static_cast < uint32_t > ( decay ) ) >> 15;
			frequency += 1u;
			value++;
		}

		if ( frequency <= 1u ) {
			uint32_t extra = ( mark - low ) >> 1;

			value += static_cast < int32_t > ( extra );
			low += 2u * extra;
		}

		if ( mark < low + frequency )
			value = -value;
		else
			low += frequency;
	}

	uint32_t high = low + frequency < 32768u ? low + frequency : 32768u;

	opus_range_update ( from, low, high, 32768u );

	return value;
}

void media::celt_coarse_energy ( opus_range& from, float* energy, int32_t start, int32_t end, bool intra, int32_t channels, int32_t lm ) {
	const uint8_t* model = celt_energy_model + ( lm * 2 + ( intra ? 1 : 0 ) ) * 42;
	float previous [ 2 ] = { 0.0f, 0.0f };
	float coefficient = intra ? 0.0f : celt_prediction [ lm ];
	float beta = intra ? celt_beta_intra : celt_beta [ lm ];
	int32_t budget = static_cast < int32_t > ( from.storage ) * 8;

	for ( int32_t i = start; i < end; i++ )
		for ( int32_t c = 0; c < channels; c++ ) {
			int32_t tell = opus_range_tell ( from );
			int32_t step = 0;

			if ( budget - tell >= 15 ) {
				int32_t at = 2 * ( i < 20 ? i : 20 );

				step = celt_laplace ( from, static_cast < uint32_t > ( model [ at ] ) << 7, static_cast < int32_t > ( model [ at + 1 ] ) << 6 );
			}
			else if ( budget - tell >= 2 ) {
				step = opus_range_icdf ( from, celt_small_energy_icdf, 2 );
				step = ( step >> 1 ) ^ -( step & 1 );
			}
			else if ( budget - tell >= 1 )
				step = -opus_range_bit ( from, 1 );
			else
				step = -1;

			float q = static_cast < float > ( step );
			float& band = energy [ i + c * celt_band_count ];

			band = band < -9.0f ? -9.0f : band;
			band = coefficient * band + previous [ c ] + q;
			previous [ c ] = previous [ c ] + q - beta * q;
		}
}

void media::celt_fine_energy ( opus_range& from, float* energy, int32_t start, int32_t end, const int32_t* fine, int32_t channels ) {
	for ( int32_t i = start; i < end; i++ ) {
		if ( fine [ i ] <= 0 )
			continue;

		for ( int32_t c = 0; c < channels; c++ ) {
			int32_t q = static_cast < int32_t > ( opus_range_bits ( from, fine [ i ] ) );
			float offset = ( static_cast < float > ( q ) + 0.5f ) * static_cast < float > ( 1 << ( 14 - fine [ i ] ) ) * ( 1.0f / 16384.0f ) - 0.5f;

			energy [ i + c * celt_band_count ] += offset;
		}
	}
}

void media::celt_energy_finalise ( opus_range& from, float* energy, int32_t start, int32_t end, const int32_t* fine, const int32_t* priority, int32_t bits_left, int32_t channels ) {
	for ( int32_t level = 0; level < 2; level++ )
		for ( int32_t i = start; i < end && bits_left >= channels; i++ ) {
			if ( fine [ i ] >= 8 || priority [ i ] != level )
				continue;

			for ( int32_t c = 0; c < channels; c++ ) {
				int32_t q = static_cast < int32_t > ( opus_range_bits ( from, 1 ) );
				float offset = ( static_cast < float > ( q ) - 0.5f ) * static_cast < float > ( 1 << ( 14 - fine [ i ] - 1 ) ) * ( 1.0f / 16384.0f );

				energy [ i + c * celt_band_count ] += offset;
				bits_left--;
			}
		}
}