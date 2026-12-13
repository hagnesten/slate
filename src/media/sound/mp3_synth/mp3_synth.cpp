#include "media/sound/mp3_synth/mp3_synth.h"
#include "media/sound/mp3_tables/mp3_tables.h"
#include "base/math/math.h"
#include "base/memory/memory.h"

void media::mp3_synth_prepare ( mp3_synth& synth ) {
	double pi = 3.141592653589793;

	for ( int32_t i = 0; i < 36; i++ )
		for ( int32_t k = 0; k < 18; k++ )
			synth.long_cos [ i ] [ k ] = static_cast < float > ( base::cosine_wide ( pi / 72.0 * static_cast < double > ( ( 2 * i + 1 + 18 ) * ( 2 * k + 1 ) ) ) );

	for ( int32_t i = 0; i < 12; i++ )
		for ( int32_t k = 0; k < 6; k++ )
			synth.short_cos [ i ] [ k ] = static_cast < float > ( base::cosine_wide ( pi / 24.0 * static_cast < double > ( ( 2 * i + 1 + 6 ) * ( 2 * k + 1 ) ) ) );

	for ( int32_t i = 0; i < 36; i++ ) {
		double at = static_cast < double > ( i ) + 0.5;
		float plain = static_cast < float > ( base::sine_wide ( pi / 36.0 * at ) );

		synth.windows [ 0 ] [ i ] = plain;
		synth.windows [ 1 ] [ i ] = i < 18 ? plain : i < 24 ? 1.0f : i < 30 ? static_cast < float > ( base::sine_wide ( pi / 12.0 * ( at - 18.0 ) ) ) : 0.0f;
		synth.windows [ 3 ] [ i ] = i < 6 ? 0.0f : i < 12 ? static_cast < float > ( base::sine_wide ( pi / 12.0 * ( at - 6.0 ) ) ) : i < 18 ? 1.0f : plain;
		synth.windows [ 2 ] [ i ] = i < 12 ? static_cast < float > ( base::sine_wide ( pi / 12.0 * at ) ) : 0.0f;
	}

	for ( int32_t i = 0; i < 64; i++ )
		for ( int32_t k = 0; k < 32; k++ )
			synth.matrix [ i ] [ k ] = static_cast < float > ( base::cosine_wide ( pi / 64.0 * static_cast < double > ( ( 16 + i ) * ( 2 * k + 1 ) ) ) );

	mp3_synth_reset ( synth );
}

void media::mp3_synth_reset ( mp3_synth& synth ) {
	base::fill ( synth.overlap, 0, sizeof ( synth.overlap ) );
	base::fill ( synth.history, 0, sizeof ( synth.history ) );
	synth.offset [ 0 ] = 0;
	synth.offset [ 1 ] = 0;
}

void media::mp3_subband ( mp3_synth& synth, int32_t channel, int32_t band, const float* lines, int32_t kind, float* slots ) {
	float out [ 36 ] = { };
	float* kept = synth.overlap [ channel ] [ band ];

	if ( kind == 2 ) {
		for ( int32_t w = 0; w < 3; w++ ) {
			for ( int32_t i = 0; i < 12; i++ ) {
				float sum = 0.0f;

				for ( int32_t k = 0; k < 6; k++ )
					sum += lines [ 3 * k + w ] * synth.short_cos [ i ] [ k ];

				out [ 6 + 6 * w + i ] += sum * synth.windows [ 2 ] [ i ];
			}
		}
	} else {
		for ( int32_t i = 0; i < 36; i++ ) {
			float sum = 0.0f;

			for ( int32_t k = 0; k < 18; k++ )
				sum += lines [ k ] * synth.long_cos [ i ] [ k ];

			out [ i ] = sum * synth.windows [ kind ] [ i ];
		}
	}

	for ( int32_t t = 0; t < mp3_slots; t++ ) {
		float value = out [ t ] + kept [ t ];

		kept [ t ] = out [ t + 18 ];
		slots [ t ] = ( band & 1 ) && ( t & 1 ) ? -value : value;
	}
}

void media::mp3_hybrid ( mp3_synth& synth, int32_t channel, const float* lines, int32_t block_type, int32_t long_end, float* times ) {
	for ( int32_t band = 0; band < mp3_subbands; band++ ) {
		float slots [ mp3_slots ];
		int32_t kind = band < long_end ? 0 : block_type;

		mp3_subband ( synth, channel, band, lines + band * mp3_slots, kind, slots );

		for ( int32_t t = 0; t < mp3_slots; t++ )
			times [ t * mp3_subbands + band ] = slots [ t ];
	}
}

void media::mp3_polyphase ( mp3_synth& synth, int32_t channel, const float* times, float* out, int32_t stride ) {
	float* v = synth.history [ channel ];

	for ( int32_t t = 0; t < mp3_slots; t++ ) {
		const float* s = times + t * mp3_subbands;
		int32_t offset = ( synth.offset [ channel ] - 64 ) & 1023;

		synth.offset [ channel ] = offset;

		for ( int32_t i = 0; i < 64; i++ ) {
			float sum = 0.0f;

			for ( int32_t k = 0; k < 32; k++ )
				sum += synth.matrix [ i ] [ k ] * s [ k ];

			v [ offset + i ] = sum;
		}

		for ( int32_t j = 0; j < 32; j++ ) {
			float sum = 0.0f;

			for ( int32_t i = 0; i < 8; i++ ) {
				sum += v [ ( offset + i * 128 + j ) & 1023 ] * mp3_window [ i * 64 + j ];
				sum += v [ ( offset + i * 128 + 96 + j ) & 1023 ] * mp3_window [ i * 64 + 32 + j ];
			}

			out [ ( t * 32 + j ) * stride ] = sum;
		}
	}
}