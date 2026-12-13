#include "media/sound/opus_celt_mdct/opus_celt_mdct.h"
#include "media/sound/opus_celt_tables/opus_celt_tables.h"
#include "base/math/math.h"

void media::celt_mdct_prepare ( celt_mdct& into ) {
	double pi = 3.141592653589793;
	double two_pi = static_cast < double > ( 2.0f * 3.141592653f );

	for ( int32_t k = 0; k < celt_fourier_size; k++ ) {
		double angle = -2.0 * pi * static_cast < double > ( k ) / static_cast < double > ( celt_fourier_size );

		into.turns [ k ].re = base::cosine_wide ( angle );
		into.turns [ k ].im = base::sine_wide ( angle );
	}

	int32_t n = 1920;

	for ( int32_t shift = 0; shift < 4; shift++ ) {
		for ( int32_t i = 0; i < n / 2; i++ )
			into.trig [ shift ] [ i ] = static_cast < float > ( base::cosine_wide ( two_pi * ( static_cast < double > ( i ) + 0.125 ) / static_cast < double > ( n ) ) );

		n >>= 1;
	}

	into.ready = true;
}

void media::celt_fourier ( const celt_mdct& with, const celt_complex* in, int32_t stride, int32_t n, celt_complex* out ) {
	if ( n % 2 != 0 ) {
		int32_t step = celt_fourier_size / n;

		for ( int32_t k = 0; k < n; k++ ) {
			double re = 0.0;
			double im = 0.0;

			for ( int32_t j = 0; j < n; j++ ) {
				const celt_complex& value = in [ j * stride ];
				const celt_complex& turn = with.turns [ ( j * k % n ) * step ];

				re += value.re * turn.re - value.im * turn.im;
				im += value.re * turn.im + value.im * turn.re;
			}

			out [ k ].re = re;
			out [ k ].im = im;
		}

		return;
	}

	int32_t half = n / 2;
	int32_t step = celt_fourier_size / n;

	celt_fourier ( with, in, stride * 2, half, out );
	celt_fourier ( with, in + stride, stride * 2, half, out + half );

	for ( int32_t k = 0; k < half; k++ ) {
		const celt_complex& turn = with.turns [ k * step ];
		celt_complex even = out [ k ];
		celt_complex odd = out [ k + half ];
		double re = odd.re * turn.re - odd.im * turn.im;
		double im = odd.re * turn.im + odd.im * turn.re;

		out [ k ].re = even.re + re;
		out [ k ].im = even.im + im;
		out [ k + half ].re = even.re - re;
		out [ k + half ].im = even.im - im;
	}
}

void media::celt_mdct_backward ( celt_mdct& with, const float* in, float* out, int32_t shift, int32_t stride ) {
	int32_t n = 1920 >> shift;
	int32_t n2 = n >> 1;
	int32_t n4 = n >> 2;
	const float* trig = with.trig [ shift ];
	int32_t overlap = celt_overlap;

	for ( int32_t i = 0; i < n4; i++ ) {
		float x1 = in [ stride * 2 * i ];
		float x2 = in [ stride * ( n2 - 1 - 2 * i ) ];
		float yr = x2 * trig [ i ] + x1 * trig [ n4 + i ];
		float yi = x1 * trig [ i ] - x2 * trig [ n4 + i ];

		with.input [ i ].re = yi;
		with.input [ i ].im = yr;
	}

	celt_fourier ( with, with.input, 1, n4, with.output );

	float* y = out + ( overlap >> 1 );

	for ( int32_t i = 0; i < n4; i++ ) {
		y [ 2 * i ] = static_cast < float > ( with.output [ i ].re );
		y [ 2 * i + 1 ] = static_cast < float > ( with.output [ i ].im );
	}

	float* yp0 = y;
	float* yp1 = y + n2 - 2;

	for ( int32_t i = 0; i < ( n4 + 1 ) >> 1; i++ ) {
		float re = yp0 [ 1 ];
		float im = yp0 [ 0 ];
		float t0 = trig [ i ];
		float t1 = trig [ n4 + i ];
		float yr = re * t0 + im * t1;
		float yi = re * t1 - im * t0;

		re = yp1 [ 1 ];
		im = yp1 [ 0 ];
		yp0 [ 0 ] = yr;
		yp1 [ 1 ] = yi;
		t0 = trig [ n4 - i - 1 ];
		t1 = trig [ n2 - i - 1 ];
		yr = re * t0 + im * t1;
		yi = re * t1 - im * t0;
		yp1 [ 0 ] = yr;
		yp0 [ 1 ] = yi;
		yp0 += 2;
		yp1 -= 2;
	}

	float* xp1 = out + overlap - 1;
	float* yp = out;
	const float* wp1 = celt_window;
	const float* wp2 = celt_window + overlap - 1;

	for ( int32_t i = 0; i < overlap / 2; i++ ) {
		float x1 = *xp1;
		float x2 = *yp;

		*yp++ = *wp2 * x2 - *wp1 * x1;
		*xp1-- = *wp1 * x2 + *wp2 * x1;
		wp1++;
		wp2--;
	}
}