#include "media/sound/aac_sbr_qmf/aac_sbr_qmf.h"
#include "media/sound/aac_sbr_tables/aac_sbr_tables.h"
#include "base/math/math.h"

void media::sbr_transform_prepare ( sbr_transform& into ) {
	double pi = 3.141592653589793;

	for ( int32_t n = 0; n < 64; n++ )
		for ( int32_t k = 0; k < 64; k++ )
			into.cosines [ n ] [ k ] = -base::cosine_wide ( pi / 64.0 * ( static_cast < double > ( n ) + 64.5 ) * ( static_cast < double > ( k ) + 0.5 ) );

	into.ready = true;
}

void media::sbr_half_inverse ( const sbr_transform& with, const float* in, float* out, double scale ) {
	double values [ 64 ] = { };

	for ( int32_t n = 0; n < 64; n++ ) {
		double sum = 0.0;

		for ( int32_t k = 0; k < 64; k++ )
			sum += static_cast < double > ( in [ k ] ) * with.cosines [ n ] [ k ];

		values [ n ] = sum * scale;
	}

	for ( int32_t n = 0; n < 64; n++ )
		out [ n ] = static_cast < float > ( values [ n ] );
}

void media::sbr_analysis ( const sbr_transform& with, const float* in, float* x, float* z, float w [ 32 ] [ 32 ] [ 2 ] ) {
	for ( int32_t i = 0; i < 320 - 32; i++ )
		x [ i ] = x [ i + 1024 ];

	for ( int32_t i = 0; i < 1024; i++ )
		x [ 288 + i ] = in [ i ];

	float* at = x;

	for ( int32_t i = 0; i < 32; i++ ) {
		for ( int32_t k = 0; k < 320; k++ )
			z [ k ] = sbr_window_half [ k ] * at [ 319 - k ];

		for ( int32_t k = 0; k < 64; k++ )
			z [ k ] = z [ k ] + z [ k + 64 ] + z [ k + 128 ] + z [ k + 192 ] + z [ k + 256 ];

		z [ 64 ] = z [ 0 ];
		z [ 65 ] = z [ 1 ];

		for ( int32_t k = 1; k < 31; k += 2 ) {
			z [ 64 + 2 * k ] = -z [ 64 - k ];
			z [ 64 + 2 * k + 1 ] = z [ k + 1 ];
			z [ 64 + 2 * k + 2 ] = -z [ 63 - k ];
			z [ 64 + 2 * k + 3 ] = z [ k + 2 ];
		}

		z [ 64 + 62 ] = -z [ 33 ];
		z [ 64 + 63 ] = z [ 32 ];
		sbr_half_inverse ( with, z + 64, z, -2.0 * 32768.0 );

		for ( int32_t k = 0; k < 32; k += 2 ) {
			w [ i ] [ k ] [ 0 ] = -z [ 63 - k ];
			w [ i ] [ k ] [ 1 ] = z [ k ];
			w [ i ] [ k + 1 ] [ 0 ] = -z [ 62 - k ];
			w [ i ] [ k + 1 ] [ 1 ] = z [ k + 1 ];
		}

		at += 32;
	}
}

void media::sbr_synthesis ( const sbr_transform& with, float* out, float x [ 2 ] [ 38 ] [ 64 ], float buffer [ 2 ] [ 64 ], float* v0, int32_t& offset ) {
	const int32_t taps [ 10 ] = { 0, 192, 256, 448, 512, 704, 768, 960, 1024, 1216 };
	int32_t saved = 1280 - 128;

	for ( int32_t i = 0; i < 32; i++ ) {
		if ( offset < 128 ) {
			for ( int32_t k = 0; k < saved; k++ )
				v0 [ sbr_synthesis_size - saved + k ] = v0 [ k ];

			offset = sbr_synthesis_size - saved - 128;
		}
		else
			offset -= 128;

		float* v = v0 + offset;

		for ( int32_t k = 1; k < 64; k += 2 )
			x [ 1 ] [ i ] [ k ] = -x [ 1 ] [ i ] [ k ];

		sbr_half_inverse ( with, x [ 0 ] [ i ], buffer [ 0 ], 1.0 / ( 64.0 * 32768.0 ) );
		sbr_half_inverse ( with, x [ 1 ] [ i ], buffer [ 1 ], 1.0 / ( 64.0 * 32768.0 ) );

		for ( int32_t k = 0; k < 64; k++ ) {
			v [ k ] = buffer [ 1 ] [ k ] - buffer [ 0 ] [ 63 - k ];
			v [ 127 - k ] = buffer [ 1 ] [ k ] + buffer [ 0 ] [ 63 - k ];
		}

		for ( int32_t k = 0; k < 64; k++ ) {
			float sum = v [ k ] * sbr_window [ k ];

			for ( int32_t t = 1; t < 10; t++ )
				sum = v [ taps [ t ] + k ] * sbr_window [ t * 64 + k ] + sum;

			out [ k ] = sum;
		}

		out += 64;
	}
}