#include "base/fourier/fourier.h"
#include "base/math/math.h"

bool base::fourier_transform ( list < float >& real, list < float >& imaginary ) {
	int32_t count = real.count ( );

	if ( count < 2 || ( count & ( count - 1 ) ) != 0 || imaginary.count ( ) != count )
		return false;

	for ( int32_t i = 1, j = 0; i < count; i++ ) {
		int32_t bit = count >> 1;

		for ( ; j & bit; bit >>= 1 )
			j ^= bit;

		j ^= bit;

		if ( i < j ) {
			float held = real [ i ];

			real [ i ] = real [ j ];
			real [ j ] = held;
			held = imaginary [ i ];
			imaginary [ i ] = imaginary [ j ];
			imaginary [ j ] = held;
		}
	}

	for ( int32_t span = 2; span <= count; span <<= 1 ) {
		float angle = -2.0f * pi / static_cast < float > ( span );
		float step_re = cosine ( angle );
		float step_im = sine ( angle );

		for ( int32_t start = 0; start < count; start += span ) {
			float turn_re = 1.0f;
			float turn_im = 0.0f;

			for ( int32_t k = 0; k < span / 2; k++ ) {
				int32_t a = start + k;
				int32_t b = a + span / 2;
				float br = real [ b ] * turn_re - imaginary [ b ] * turn_im;
				float bi = real [ b ] * turn_im + imaginary [ b ] * turn_re;
				float next_re = turn_re * step_re - turn_im * step_im;

				real [ b ] = real [ a ] - br;
				imaginary [ b ] = imaginary [ a ] - bi;
				real [ a ] += br;
				imaginary [ a ] += bi;
				turn_im = turn_re * step_im + turn_im * step_re;
				turn_re = next_re;
			}
		}
	}

	return true;
}