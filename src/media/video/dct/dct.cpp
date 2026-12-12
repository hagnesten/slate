#include "media/video/dct/dct.h"

const double media::dct_cosines [ 8 ] = { 1.0, 0.98078528040323043, 0.92387953251128674, 0.83146961230254524, 0.70710678118654752, 0.55557023301960218, 0.38268343236508977, 0.19509032201612826 };

double media::dct_cosine ( int32_t step ) {
	step &= 31;

	if ( step > 16 )
		step = 32 - step;

	if ( step > 8 )
		return -dct_cosines [ 16 - step ];

	return step == 8 ? 0.0 : dct_cosines [ step ];
}

void media::dct_basis ( double* into ) {
	for ( int32_t x = 0; x < 8; x++ )
		for ( int32_t u = 0; u < 8; u++ )
			into [ x * 8 + u ] = ( u == 0 ? dct_cosines [ 4 ] : 1.0 ) * dct_cosine ( ( 2 * x + 1 ) * u ) * 0.5;
}

void media::dct_inverse ( const double* basis, const double* in, double* out ) {
	double middle [ 64 ];

	for ( int32_t v = 0; v < 8; v++ ) {
		for ( int32_t x = 0; x < 8; x++ ) {
			double sum = 0.0;

			for ( int32_t u = 0; u < 8; u++ )
				sum += basis [ x * 8 + u ] * in [ v * 8 + u ];

			middle [ v * 8 + x ] = sum;
		}
	}

	for ( int32_t y = 0; y < 8; y++ ) {
		for ( int32_t x = 0; x < 8; x++ ) {
			double sum = 0.0;

			for ( int32_t v = 0; v < 8; v++ )
				sum += basis [ y * 8 + v ] * middle [ v * 8 + x ];

			out [ y * 8 + x ] = sum;
		}
	}
}

void media::dct_forward ( const double* basis, const double* in, double* out ) {
	double middle [ 64 ];

	for ( int32_t y = 0; y < 8; y++ ) {
		for ( int32_t u = 0; u < 8; u++ ) {
			double sum = 0.0;

			for ( int32_t x = 0; x < 8; x++ )
				sum += basis [ x * 8 + u ] * in [ y * 8 + x ];

			middle [ y * 8 + u ] = sum;
		}
	}

	for ( int32_t v = 0; v < 8; v++ ) {
		for ( int32_t u = 0; u < 8; u++ ) {
			double sum = 0.0;

			for ( int32_t y = 0; y < 8; y++ )
				sum += basis [ y * 8 + v ] * middle [ y * 8 + u ];

			out [ v * 8 + u ] = sum;
		}
	}
}