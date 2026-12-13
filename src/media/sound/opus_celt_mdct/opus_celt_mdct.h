#pragma once

#include "base/types/types.h"

namespace media {
	constexpr int32_t celt_fourier_size = 480;

	struct celt_complex {
		double re = 0.0;
		double im = 0.0;
	};

	struct celt_mdct {
		bool ready = false;
		celt_complex turns [ celt_fourier_size ];
		float trig [ 4 ] [ 960 ] = { };
		celt_complex input [ celt_fourier_size ];
		celt_complex output [ celt_fourier_size ];
	};

	void celt_mdct_prepare ( celt_mdct& into );

	void celt_fourier ( const celt_mdct& with, const celt_complex* in, int32_t stride, int32_t n, celt_complex* out );

	void celt_mdct_backward ( celt_mdct& with, const float* in, float* out, int32_t shift, int32_t stride );
}