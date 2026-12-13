#include "base/matrix/matrix.h"

void base::matrix_identity ( float* out ) {
	for ( int32_t i = 0; i < 9; i++ )
		out [ i ] = i % 4 == 0 ? 1.0f : 0.0f;
}

void base::matrix_multiply ( const float* a, const float* b, float* out ) {
	float made [ 9 ];

	for ( int32_t row = 0; row < 3; row++ )
		for ( int32_t column = 0; column < 3; column++ )
			made [ row * 3 + column ] = a [ row * 3 ] * b [ column ] + a [ row * 3 + 1 ] * b [ 3 + column ] + a [ row * 3 + 2 ] * b [ 6 + column ];

	for ( int32_t i = 0; i < 9; i++ )
		out [ i ] = made [ i ];
}

bool base::matrix_invert ( const float* m, float* out ) {
	double v [ 9 ];

	for ( int32_t i = 0; i < 9; i++ )
		v [ i ] = m [ i ];

	double co [ 9 ] = { v [ 4 ] * v [ 8 ] - v [ 5 ] * v [ 7 ], v [ 2 ] * v [ 7 ] - v [ 1 ] * v [ 8 ], v [ 1 ] * v [ 5 ] - v [ 2 ] * v [ 4 ], v [ 5 ] * v [ 6 ] - v [ 3 ] * v [ 8 ], v [ 0 ] * v [ 8 ] - v [ 2 ] * v [ 6 ], v [ 2 ] * v [ 3 ] - v [ 0 ] * v [ 5 ], v [ 3 ] * v [ 7 ] - v [ 4 ] * v [ 6 ], v [ 1 ] * v [ 6 ] - v [ 0 ] * v [ 7 ], v [ 0 ] * v [ 4 ] - v [ 1 ] * v [ 3 ] };
	double det = v [ 0 ] * co [ 0 ] + v [ 1 ] * co [ 3 ] + v [ 2 ] * co [ 6 ];

	if ( det > -1e-12 && det < 1e-12 )
		return false;

	for ( int32_t i = 0; i < 9; i++ )
		out [ i ] = static_cast < float > ( co [ i ] / det );

	return true;
}

void base::matrix_apply ( const float* m, const float* in, float* out ) {
	float x = in [ 0 ];
	float y = in [ 1 ];
	float z = in [ 2 ];

	out [ 0 ] = m [ 0 ] * x + m [ 1 ] * y + m [ 2 ] * z;
	out [ 1 ] = m [ 3 ] * x + m [ 4 ] * y + m [ 5 ] * z;
	out [ 2 ] = m [ 6 ] * x + m [ 7 ] * y + m [ 8 ] * z;
}

void base::matrix_scale_columns ( const float* m, const float* by, float* out ) {
	for ( int32_t i = 0; i < 9; i++ )
		out [ i ] = m [ i ] * by [ i % 3 ];
}