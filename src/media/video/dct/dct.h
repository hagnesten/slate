#pragma once

#include "base/types/types.h"

namespace media {
	extern const double dct_cosines [ 8 ];

	double dct_cosine ( int32_t step );

	void dct_basis ( double* into );

	void dct_inverse ( const double* basis, const double* in, double* out );

	void dct_forward ( const double* basis, const double* in, double* out );
}