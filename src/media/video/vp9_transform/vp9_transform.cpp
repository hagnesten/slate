#include "media/video/vp9_transform/vp9_transform.h"

int32_t media::vp9_round14 ( int64_t value ) {
	return static_cast < int32_t > ( ( value + ( 1 << 13 ) ) >> 14 );
}

void media::vp9_idct4 ( const int32_t* in, int32_t* out ) {
	int32_t s0 = vp9_round14 ( ( static_cast < int64_t > ( in [ 0 ] ) + in [ 2 ] ) * vp9_c16 );
	int32_t s1 = vp9_round14 ( ( static_cast < int64_t > ( in [ 0 ] ) - in [ 2 ] ) * vp9_c16 );
	int32_t s2 = vp9_round14 ( in [ 1 ] * vp9_c24 - in [ 3 ] * vp9_c8 );
	int32_t s3 = vp9_round14 ( in [ 1 ] * vp9_c8 + in [ 3 ] * vp9_c24 );

	out [ 0 ] = s0 + s3;
	out [ 1 ] = s1 + s2;
	out [ 2 ] = s1 - s2;
	out [ 3 ] = s0 - s3;
}

void media::vp9_iadst4 ( const int32_t* in, int32_t* out ) {
	int64_t x0 = in [ 0 ];
	int64_t x1 = in [ 1 ];
	int64_t x2 = in [ 2 ];
	int64_t x3 = in [ 3 ];

	if ( !( x0 | x1 | x2 | x3 ) ) {
		out [ 0 ] = out [ 1 ] = out [ 2 ] = out [ 3 ] = 0;

		return;
	}

	int64_t s0 = vp9_sin1 * x0 + vp9_sin4 * x2 + vp9_sin2 * x3;
	int64_t s1 = vp9_sin2 * x0 - vp9_sin1 * x2 - vp9_sin4 * x3;
	int64_t s3 = vp9_sin3 * x1;
	int64_t s2 = vp9_sin3 * static_cast < int32_t > ( x0 - x2 + x3 );

	out [ 0 ] = vp9_round14 ( s0 + s3 );
	out [ 1 ] = vp9_round14 ( s1 + s3 );
	out [ 2 ] = vp9_round14 ( s2 );
	out [ 3 ] = vp9_round14 ( s0 + s1 - s3 );
}

void media::vp9_idct8 ( const int32_t* in, int32_t* out ) {
	int32_t a [ 8 ];
	int32_t b [ 8 ];

	a [ 0 ] = in [ 0 ];
	a [ 2 ] = in [ 4 ];
	a [ 1 ] = in [ 2 ];
	a [ 3 ] = in [ 6 ];
	a [ 4 ] = vp9_round14 ( in [ 1 ] * vp9_c28 - in [ 7 ] * vp9_c4 );
	a [ 7 ] = vp9_round14 ( in [ 1 ] * vp9_c4 + in [ 7 ] * vp9_c28 );
	a [ 5 ] = vp9_round14 ( in [ 5 ] * vp9_c12 - in [ 3 ] * vp9_c20 );
	a [ 6 ] = vp9_round14 ( in [ 5 ] * vp9_c20 + in [ 3 ] * vp9_c12 );
	b [ 0 ] = vp9_round14 ( ( static_cast < int64_t > ( a [ 0 ] ) + a [ 2 ] ) * vp9_c16 );
	b [ 1 ] = vp9_round14 ( ( static_cast < int64_t > ( a [ 0 ] ) - a [ 2 ] ) * vp9_c16 );
	b [ 2 ] = vp9_round14 ( a [ 1 ] * vp9_c24 - a [ 3 ] * vp9_c8 );
	b [ 3 ] = vp9_round14 ( a [ 1 ] * vp9_c8 + a [ 3 ] * vp9_c24 );
	b [ 4 ] = a [ 4 ] + a [ 5 ];
	b [ 5 ] = a [ 4 ] - a [ 5 ];
	b [ 6 ] = -a [ 6 ] + a [ 7 ];
	b [ 7 ] = a [ 6 ] + a [ 7 ];
	a [ 0 ] = b [ 0 ] + b [ 3 ];
	a [ 1 ] = b [ 1 ] + b [ 2 ];
	a [ 2 ] = b [ 1 ] - b [ 2 ];
	a [ 3 ] = b [ 0 ] - b [ 3 ];
	a [ 4 ] = b [ 4 ];
	a [ 5 ] = vp9_round14 ( ( static_cast < int64_t > ( b [ 6 ] ) - b [ 5 ] ) * vp9_c16 );
	a [ 6 ] = vp9_round14 ( ( static_cast < int64_t > ( b [ 5 ] ) + b [ 6 ] ) * vp9_c16 );
	a [ 7 ] = b [ 7 ];

	for ( int32_t i = 0; i < 4; i++ ) {
		out [ i ] = a [ i ] + a [ 7 - i ];
		out [ 7 - i ] = a [ i ] - a [ 7 - i ];
	}
}

void media::vp9_iadst8 ( const int32_t* in, int32_t* out ) {
	int64_t x0 = in [ 7 ];
	int64_t x1 = in [ 0 ];
	int64_t x2 = in [ 5 ];
	int64_t x3 = in [ 2 ];
	int64_t x4 = in [ 3 ];
	int64_t x5 = in [ 4 ];
	int64_t x6 = in [ 1 ];
	int64_t x7 = in [ 6 ];

	if ( !( x0 | x1 | x2 | x3 | x4 | x5 | x6 | x7 ) ) {
		for ( int32_t i = 0; i < 8; i++ )
			out [ i ] = 0;

		return;
	}

	int64_t s0 = vp9_c2 * x0 + vp9_c30 * x1;
	int64_t s1 = vp9_c30 * x0 - vp9_c2 * x1;
	int64_t s2 = vp9_c10 * x2 + vp9_c22 * x3;
	int64_t s3 = vp9_c22 * x2 - vp9_c10 * x3;
	int64_t s4 = vp9_c18 * x4 + vp9_c14 * x5;
	int64_t s5 = vp9_c14 * x4 - vp9_c18 * x5;
	int64_t s6 = vp9_c26 * x6 + vp9_c6 * x7;
	int64_t s7 = vp9_c6 * x6 - vp9_c26 * x7;

	x0 = vp9_round14 ( s0 + s4 );
	x1 = vp9_round14 ( s1 + s5 );
	x2 = vp9_round14 ( s2 + s6 );
	x3 = vp9_round14 ( s3 + s7 );
	x4 = vp9_round14 ( s0 - s4 );
	x5 = vp9_round14 ( s1 - s5 );
	x6 = vp9_round14 ( s2 - s6 );
	x7 = vp9_round14 ( s3 - s7 );
	s0 = x0;
	s1 = x1;
	s2 = x2;
	s3 = x3;
	s4 = vp9_c8 * x4 + vp9_c24 * x5;
	s5 = vp9_c24 * x4 - vp9_c8 * x5;
	s6 = -vp9_c24 * x6 + vp9_c8 * x7;
	s7 = vp9_c8 * x6 + vp9_c24 * x7;
	x0 = s0 + s2;
	x1 = s1 + s3;
	x2 = s0 - s2;
	x3 = s1 - s3;
	x4 = vp9_round14 ( s4 + s6 );
	x5 = vp9_round14 ( s5 + s7 );
	x6 = vp9_round14 ( s4 - s6 );
	x7 = vp9_round14 ( s5 - s7 );
	int64_t y2 = vp9_round14 ( vp9_c16 * ( x2 + x3 ) );
	int64_t y3 = vp9_round14 ( vp9_c16 * ( x2 - x3 ) );
	int64_t y6 = vp9_round14 ( vp9_c16 * ( x6 + x7 ) );
	int64_t y7 = vp9_round14 ( vp9_c16 * ( x6 - x7 ) );

	out [ 0 ] = static_cast < int32_t > ( x0 );
	out [ 1 ] = static_cast < int32_t > ( -x4 );
	out [ 2 ] = static_cast < int32_t > ( y6 );
	out [ 3 ] = static_cast < int32_t > ( -y2 );
	out [ 4 ] = static_cast < int32_t > ( y3 );
	out [ 5 ] = static_cast < int32_t > ( -y7 );
	out [ 6 ] = static_cast < int32_t > ( x5 );
	out [ 7 ] = static_cast < int32_t > ( -x1 );
}

void media::vp9_idct16 ( const int32_t* in, int32_t* out ) {
	int32_t a [ 16 ];
	int32_t b [ 16 ];
	const int32_t order [ 16 ] = { 0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15 };

	for ( int32_t i = 0; i < 16; i++ )
		a [ i ] = in [ order [ i ] ];

	for ( int32_t i = 0; i < 8; i++ )
		b [ i ] = a [ i ];

	b [ 8 ] = vp9_round14 ( a [ 8 ] * vp9_c30 - a [ 15 ] * vp9_c2 );
	b [ 15 ] = vp9_round14 ( a [ 8 ] * vp9_c2 + a [ 15 ] * vp9_c30 );
	b [ 9 ] = vp9_round14 ( a [ 9 ] * vp9_c14 - a [ 14 ] * vp9_c18 );
	b [ 14 ] = vp9_round14 ( a [ 9 ] * vp9_c18 + a [ 14 ] * vp9_c14 );
	b [ 10 ] = vp9_round14 ( a [ 10 ] * vp9_c22 - a [ 13 ] * vp9_c10 );
	b [ 13 ] = vp9_round14 ( a [ 10 ] * vp9_c10 + a [ 13 ] * vp9_c22 );
	b [ 11 ] = vp9_round14 ( a [ 11 ] * vp9_c6 - a [ 12 ] * vp9_c26 );
	b [ 12 ] = vp9_round14 ( a [ 11 ] * vp9_c26 + a [ 12 ] * vp9_c6 );
	a [ 0 ] = b [ 0 ];
	a [ 1 ] = b [ 1 ];
	a [ 2 ] = b [ 2 ];
	a [ 3 ] = b [ 3 ];
	a [ 4 ] = vp9_round14 ( b [ 4 ] * vp9_c28 - b [ 7 ] * vp9_c4 );
	a [ 7 ] = vp9_round14 ( b [ 4 ] * vp9_c4 + b [ 7 ] * vp9_c28 );
	a [ 5 ] = vp9_round14 ( b [ 5 ] * vp9_c12 - b [ 6 ] * vp9_c20 );
	a [ 6 ] = vp9_round14 ( b [ 5 ] * vp9_c20 + b [ 6 ] * vp9_c12 );
	a [ 8 ] = b [ 8 ] + b [ 9 ];
	a [ 9 ] = b [ 8 ] - b [ 9 ];
	a [ 10 ] = -b [ 10 ] + b [ 11 ];
	a [ 11 ] = b [ 10 ] + b [ 11 ];
	a [ 12 ] = b [ 12 ] + b [ 13 ];
	a [ 13 ] = b [ 12 ] - b [ 13 ];
	a [ 14 ] = -b [ 14 ] + b [ 15 ];
	a [ 15 ] = b [ 14 ] + b [ 15 ];
	b [ 0 ] = vp9_round14 ( ( static_cast < int64_t > ( a [ 0 ] ) + a [ 1 ] ) * vp9_c16 );
	b [ 1 ] = vp9_round14 ( ( static_cast < int64_t > ( a [ 0 ] ) - a [ 1 ] ) * vp9_c16 );
	b [ 2 ] = vp9_round14 ( a [ 2 ] * vp9_c24 - a [ 3 ] * vp9_c8 );
	b [ 3 ] = vp9_round14 ( a [ 2 ] * vp9_c8 + a [ 3 ] * vp9_c24 );
	b [ 4 ] = a [ 4 ] + a [ 5 ];
	b [ 5 ] = a [ 4 ] - a [ 5 ];
	b [ 6 ] = -a [ 6 ] + a [ 7 ];
	b [ 7 ] = a [ 6 ] + a [ 7 ];
	b [ 8 ] = a [ 8 ];
	b [ 15 ] = a [ 15 ];
	b [ 9 ] = vp9_round14 ( -a [ 9 ] * vp9_c8 + a [ 14 ] * vp9_c24 );
	b [ 14 ] = vp9_round14 ( a [ 9 ] * vp9_c24 + a [ 14 ] * vp9_c8 );
	b [ 10 ] = vp9_round14 ( -a [ 10 ] * vp9_c24 - a [ 13 ] * vp9_c8 );
	b [ 13 ] = vp9_round14 ( -a [ 10 ] * vp9_c8 + a [ 13 ] * vp9_c24 );
	b [ 11 ] = a [ 11 ];
	b [ 12 ] = a [ 12 ];
	a [ 0 ] = b [ 0 ] + b [ 3 ];
	a [ 1 ] = b [ 1 ] + b [ 2 ];
	a [ 2 ] = b [ 1 ] - b [ 2 ];
	a [ 3 ] = b [ 0 ] - b [ 3 ];
	a [ 4 ] = b [ 4 ];
	a [ 5 ] = vp9_round14 ( ( static_cast < int64_t > ( b [ 6 ] ) - b [ 5 ] ) * vp9_c16 );
	a [ 6 ] = vp9_round14 ( ( static_cast < int64_t > ( b [ 5 ] ) + b [ 6 ] ) * vp9_c16 );
	a [ 7 ] = b [ 7 ];
	a [ 8 ] = b [ 8 ] + b [ 11 ];
	a [ 9 ] = b [ 9 ] + b [ 10 ];
	a [ 10 ] = b [ 9 ] - b [ 10 ];
	a [ 11 ] = b [ 8 ] - b [ 11 ];
	a [ 12 ] = -b [ 12 ] + b [ 15 ];
	a [ 13 ] = -b [ 13 ] + b [ 14 ];
	a [ 14 ] = b [ 13 ] + b [ 14 ];
	a [ 15 ] = b [ 12 ] + b [ 15 ];

	for ( int32_t i = 0; i < 4; i++ ) {
		b [ i ] = a [ i ] + a [ 7 - i ];
		b [ 7 - i ] = a [ i ] - a [ 7 - i ];
	}

	b [ 8 ] = a [ 8 ];
	b [ 9 ] = a [ 9 ];
	b [ 10 ] = vp9_round14 ( ( static_cast < int64_t > ( -a [ 10 ] ) + a [ 13 ] ) * vp9_c16 );
	b [ 13 ] = vp9_round14 ( ( static_cast < int64_t > ( a [ 10 ] ) + a [ 13 ] ) * vp9_c16 );
	b [ 11 ] = vp9_round14 ( ( static_cast < int64_t > ( -a [ 11 ] ) + a [ 12 ] ) * vp9_c16 );
	b [ 12 ] = vp9_round14 ( ( static_cast < int64_t > ( a [ 11 ] ) + a [ 12 ] ) * vp9_c16 );
	b [ 14 ] = a [ 14 ];
	b [ 15 ] = a [ 15 ];

	for ( int32_t i = 0; i < 8; i++ ) {
		out [ i ] = b [ i ] + b [ 15 - i ];
		out [ 15 - i ] = b [ i ] - b [ 15 - i ];
	}
}

void media::vp9_iadst16 ( const int32_t* in, int32_t* out ) {
	const int32_t order [ 16 ] = { 15, 0, 13, 2, 11, 4, 9, 6, 7, 8, 5, 10, 3, 12, 1, 14 };
	int64_t x [ 16 ];
	int64_t s [ 16 ];
	int64_t any = 0;

	for ( int32_t i = 0; i < 16; i++ ) {
		x [ i ] = in [ order [ i ] ];
		any |= x [ i ];
	}

	if ( !any ) {
		for ( int32_t i = 0; i < 16; i++ )
			out [ i ] = 0;

		return;
	}

	const int64_t first [ 8 ] [ 2 ] = { { vp9_c1, vp9_c31 }, { vp9_c5, vp9_c27 }, { vp9_c9, vp9_c23 }, { vp9_c13, vp9_c19 }, { vp9_c17, vp9_c15 }, { vp9_c21, vp9_c11 }, { vp9_c25, vp9_c7 }, { vp9_c29, vp9_c3 } };

	for ( int32_t i = 0; i < 8; i++ ) {
		s [ 2 * i ] = x [ 2 * i ] * first [ i ] [ 0 ] + x [ 2 * i + 1 ] * first [ i ] [ 1 ];
		s [ 2 * i + 1 ] = x [ 2 * i ] * first [ i ] [ 1 ] - x [ 2 * i + 1 ] * first [ i ] [ 0 ];
	}

	for ( int32_t i = 0; i < 8; i++ ) {
		x [ i ] = vp9_round14 ( s [ i ] + s [ i + 8 ] );
		x [ i + 8 ] = vp9_round14 ( s [ i ] - s [ i + 8 ] );
	}

	for ( int32_t i = 0; i < 8; i++ )
		s [ i ] = x [ i ];

	s [ 8 ] = x [ 8 ] * vp9_c4 + x [ 9 ] * vp9_c28;
	s [ 9 ] = x [ 8 ] * vp9_c28 - x [ 9 ] * vp9_c4;
	s [ 10 ] = x [ 10 ] * vp9_c20 + x [ 11 ] * vp9_c12;
	s [ 11 ] = x [ 10 ] * vp9_c12 - x [ 11 ] * vp9_c20;
	s [ 12 ] = -x [ 12 ] * vp9_c28 + x [ 13 ] * vp9_c4;
	s [ 13 ] = x [ 12 ] * vp9_c4 + x [ 13 ] * vp9_c28;
	s [ 14 ] = -x [ 14 ] * vp9_c12 + x [ 15 ] * vp9_c20;
	s [ 15 ] = x [ 14 ] * vp9_c20 + x [ 15 ] * vp9_c12;

	for ( int32_t i = 0; i < 4; i++ ) {
		x [ i ] = s [ i ] + s [ i + 4 ];
		x [ i + 4 ] = s [ i ] - s [ i + 4 ];
		x [ i + 8 ] = vp9_round14 ( s [ i + 8 ] + s [ i + 12 ] );
		x [ i + 12 ] = vp9_round14 ( s [ i + 8 ] - s [ i + 12 ] );
	}

	for ( int32_t half = 0; half < 16; half += 8 ) {
		s [ half ] = x [ half ];
		s [ half + 1 ] = x [ half + 1 ];
		s [ half + 2 ] = x [ half + 2 ];
		s [ half + 3 ] = x [ half + 3 ];
		s [ half + 4 ] = x [ half + 4 ] * vp9_c8 + x [ half + 5 ] * vp9_c24;
		s [ half + 5 ] = x [ half + 4 ] * vp9_c24 - x [ half + 5 ] * vp9_c8;
		s [ half + 6 ] = -x [ half + 6 ] * vp9_c24 + x [ half + 7 ] * vp9_c8;
		s [ half + 7 ] = x [ half + 6 ] * vp9_c8 + x [ half + 7 ] * vp9_c24;
		x [ half ] = s [ half ] + s [ half + 2 ];
		x [ half + 1 ] = s [ half + 1 ] + s [ half + 3 ];
		x [ half + 2 ] = s [ half ] - s [ half + 2 ];
		x [ half + 3 ] = s [ half + 1 ] - s [ half + 3 ];
		x [ half + 4 ] = vp9_round14 ( s [ half + 4 ] + s [ half + 6 ] );
		x [ half + 5 ] = vp9_round14 ( s [ half + 5 ] + s [ half + 7 ] );
		x [ half + 6 ] = vp9_round14 ( s [ half + 4 ] - s [ half + 6 ] );
		x [ half + 7 ] = vp9_round14 ( s [ half + 5 ] - s [ half + 7 ] );
	}

	int64_t y2 = vp9_round14 ( -vp9_c16 * ( x [ 2 ] + x [ 3 ] ) );
	int64_t y3 = vp9_round14 ( vp9_c16 * ( x [ 2 ] - x [ 3 ] ) );
	int64_t y6 = vp9_round14 ( vp9_c16 * ( x [ 6 ] + x [ 7 ] ) );
	int64_t y7 = vp9_round14 ( vp9_c16 * ( -x [ 6 ] + x [ 7 ] ) );
	int64_t y10 = vp9_round14 ( vp9_c16 * ( x [ 10 ] + x [ 11 ] ) );
	int64_t y11 = vp9_round14 ( vp9_c16 * ( -x [ 10 ] + x [ 11 ] ) );
	int64_t y14 = vp9_round14 ( -vp9_c16 * ( x [ 14 ] + x [ 15 ] ) );
	int64_t y15 = vp9_round14 ( vp9_c16 * ( x [ 14 ] - x [ 15 ] ) );

	out [ 0 ] = static_cast < int32_t > ( x [ 0 ] );
	out [ 1 ] = static_cast < int32_t > ( -x [ 8 ] );
	out [ 2 ] = static_cast < int32_t > ( x [ 12 ] );
	out [ 3 ] = static_cast < int32_t > ( -x [ 4 ] );
	out [ 4 ] = static_cast < int32_t > ( y6 );
	out [ 5 ] = static_cast < int32_t > ( y14 );
	out [ 6 ] = static_cast < int32_t > ( y10 );
	out [ 7 ] = static_cast < int32_t > ( y2 );
	out [ 8 ] = static_cast < int32_t > ( y3 );
	out [ 9 ] = static_cast < int32_t > ( y11 );
	out [ 10 ] = static_cast < int32_t > ( y15 );
	out [ 11 ] = static_cast < int32_t > ( y7 );
	out [ 12 ] = static_cast < int32_t > ( x [ 5 ] );
	out [ 13 ] = static_cast < int32_t > ( -x [ 13 ] );
	out [ 14 ] = static_cast < int32_t > ( x [ 9 ] );
	out [ 15 ] = static_cast < int32_t > ( -x [ 1 ] );
}

void media::vp9_idct32 ( const int32_t* in, int32_t* out ) {
	int32_t a [ 32 ];
	int32_t b [ 32 ];
	const int32_t order [ 16 ] = { 0, 16, 8, 24, 4, 20, 12, 28, 2, 18, 10, 26, 6, 22, 14, 30 };
	const int32_t pairs [ 8 ] [ 2 ] = { { 1, 31 }, { 17, 15 }, { 9, 23 }, { 25, 7 }, { 5, 27 }, { 21, 11 }, { 13, 19 }, { 29, 3 } };
	const int64_t angles [ 8 ] [ 2 ] = { { vp9_c31, vp9_c1 }, { vp9_c15, vp9_c17 }, { vp9_c23, vp9_c9 }, { vp9_c7, vp9_c25 }, { vp9_c27, vp9_c5 }, { vp9_c11, vp9_c21 }, { vp9_c19, vp9_c13 }, { vp9_c3, vp9_c29 } };

	for ( int32_t i = 0; i < 16; i++ )
		a [ i ] = in [ order [ i ] ];

	for ( int32_t i = 0; i < 8; i++ ) {
		int64_t p = in [ pairs [ i ] [ 0 ] ];
		int64_t q = in [ pairs [ i ] [ 1 ] ];

		a [ 16 + i ] = vp9_round14 ( p * angles [ i ] [ 0 ] - q * angles [ i ] [ 1 ] );
		a [ 31 - i ] = vp9_round14 ( p * angles [ i ] [ 1 ] + q * angles [ i ] [ 0 ] );
	}

	for ( int32_t i = 0; i < 8; i++ )
		b [ i ] = a [ i ];

	b [ 8 ] = vp9_round14 ( a [ 8 ] * vp9_c30 - a [ 15 ] * vp9_c2 );
	b [ 15 ] = vp9_round14 ( a [ 8 ] * vp9_c2 + a [ 15 ] * vp9_c30 );
	b [ 9 ] = vp9_round14 ( a [ 9 ] * vp9_c14 - a [ 14 ] * vp9_c18 );
	b [ 14 ] = vp9_round14 ( a [ 9 ] * vp9_c18 + a [ 14 ] * vp9_c14 );
	b [ 10 ] = vp9_round14 ( a [ 10 ] * vp9_c22 - a [ 13 ] * vp9_c10 );
	b [ 13 ] = vp9_round14 ( a [ 10 ] * vp9_c10 + a [ 13 ] * vp9_c22 );
	b [ 11 ] = vp9_round14 ( a [ 11 ] * vp9_c6 - a [ 12 ] * vp9_c26 );
	b [ 12 ] = vp9_round14 ( a [ 11 ] * vp9_c26 + a [ 12 ] * vp9_c6 );

	for ( int32_t k = 16; k < 32; k += 4 ) {
		b [ k ] = a [ k ] + a [ k + 1 ];
		b [ k + 1 ] = a [ k ] - a [ k + 1 ];
		b [ k + 2 ] = -a [ k + 2 ] + a [ k + 3 ];
		b [ k + 3 ] = a [ k + 2 ] + a [ k + 3 ];
	}

	a [ 0 ] = b [ 0 ];
	a [ 1 ] = b [ 1 ];
	a [ 2 ] = b [ 2 ];
	a [ 3 ] = b [ 3 ];
	a [ 4 ] = vp9_round14 ( b [ 4 ] * vp9_c28 - b [ 7 ] * vp9_c4 );
	a [ 7 ] = vp9_round14 ( b [ 4 ] * vp9_c4 + b [ 7 ] * vp9_c28 );
	a [ 5 ] = vp9_round14 ( b [ 5 ] * vp9_c12 - b [ 6 ] * vp9_c20 );
	a [ 6 ] = vp9_round14 ( b [ 5 ] * vp9_c20 + b [ 6 ] * vp9_c12 );

	for ( int32_t k = 8; k < 16; k += 4 ) {
		a [ k ] = b [ k ] + b [ k + 1 ];
		a [ k + 1 ] = b [ k ] - b [ k + 1 ];
		a [ k + 2 ] = -b [ k + 2 ] + b [ k + 3 ];
		a [ k + 3 ] = b [ k + 2 ] + b [ k + 3 ];
	}

	a [ 16 ] = b [ 16 ];
	a [ 31 ] = b [ 31 ];
	a [ 17 ] = vp9_round14 ( -b [ 17 ] * vp9_c4 + b [ 30 ] * vp9_c28 );
	a [ 30 ] = vp9_round14 ( b [ 17 ] * vp9_c28 + b [ 30 ] * vp9_c4 );
	a [ 18 ] = vp9_round14 ( -b [ 18 ] * vp9_c28 - b [ 29 ] * vp9_c4 );
	a [ 29 ] = vp9_round14 ( -b [ 18 ] * vp9_c4 + b [ 29 ] * vp9_c28 );
	a [ 19 ] = b [ 19 ];
	a [ 20 ] = b [ 20 ];
	a [ 21 ] = vp9_round14 ( -b [ 21 ] * vp9_c20 + b [ 26 ] * vp9_c12 );
	a [ 26 ] = vp9_round14 ( b [ 21 ] * vp9_c12 + b [ 26 ] * vp9_c20 );
	a [ 22 ] = vp9_round14 ( -b [ 22 ] * vp9_c12 - b [ 25 ] * vp9_c20 );
	a [ 25 ] = vp9_round14 ( -b [ 22 ] * vp9_c20 + b [ 25 ] * vp9_c12 );
	a [ 23 ] = b [ 23 ];
	a [ 24 ] = b [ 24 ];
	a [ 27 ] = b [ 27 ];
	a [ 28 ] = b [ 28 ];
	b [ 0 ] = vp9_round14 ( ( static_cast < int64_t > ( a [ 0 ] ) + a [ 1 ] ) * vp9_c16 );
	b [ 1 ] = vp9_round14 ( ( static_cast < int64_t > ( a [ 0 ] ) - a [ 1 ] ) * vp9_c16 );
	b [ 2 ] = vp9_round14 ( a [ 2 ] * vp9_c24 - a [ 3 ] * vp9_c8 );
	b [ 3 ] = vp9_round14 ( a [ 2 ] * vp9_c8 + a [ 3 ] * vp9_c24 );
	b [ 4 ] = a [ 4 ] + a [ 5 ];
	b [ 5 ] = a [ 4 ] - a [ 5 ];
	b [ 6 ] = -a [ 6 ] + a [ 7 ];
	b [ 7 ] = a [ 6 ] + a [ 7 ];
	b [ 8 ] = a [ 8 ];
	b [ 15 ] = a [ 15 ];
	b [ 9 ] = vp9_round14 ( -a [ 9 ] * vp9_c8 + a [ 14 ] * vp9_c24 );
	b [ 14 ] = vp9_round14 ( a [ 9 ] * vp9_c24 + a [ 14 ] * vp9_c8 );
	b [ 10 ] = vp9_round14 ( -a [ 10 ] * vp9_c24 - a [ 13 ] * vp9_c8 );
	b [ 13 ] = vp9_round14 ( -a [ 10 ] * vp9_c8 + a [ 13 ] * vp9_c24 );
	b [ 11 ] = a [ 11 ];
	b [ 12 ] = a [ 12 ];

	for ( int32_t k = 16; k < 32; k += 8 ) {
		b [ k ] = a [ k ] + a [ k + 3 ];
		b [ k + 1 ] = a [ k + 1 ] + a [ k + 2 ];
		b [ k + 2 ] = a [ k + 1 ] - a [ k + 2 ];
		b [ k + 3 ] = a [ k ] - a [ k + 3 ];
		b [ k + 4 ] = -a [ k + 4 ] + a [ k + 7 ];
		b [ k + 5 ] = -a [ k + 5 ] + a [ k + 6 ];
		b [ k + 6 ] = a [ k + 5 ] + a [ k + 6 ];
		b [ k + 7 ] = a [ k + 4 ] + a [ k + 7 ];
	}

	a [ 0 ] = b [ 0 ] + b [ 3 ];
	a [ 1 ] = b [ 1 ] + b [ 2 ];
	a [ 2 ] = b [ 1 ] - b [ 2 ];
	a [ 3 ] = b [ 0 ] - b [ 3 ];
	a [ 4 ] = b [ 4 ];
	a [ 5 ] = vp9_round14 ( ( static_cast < int64_t > ( b [ 6 ] ) - b [ 5 ] ) * vp9_c16 );
	a [ 6 ] = vp9_round14 ( ( static_cast < int64_t > ( b [ 5 ] ) + b [ 6 ] ) * vp9_c16 );
	a [ 7 ] = b [ 7 ];
	a [ 8 ] = b [ 8 ] + b [ 11 ];
	a [ 9 ] = b [ 9 ] + b [ 10 ];
	a [ 10 ] = b [ 9 ] - b [ 10 ];
	a [ 11 ] = b [ 8 ] - b [ 11 ];
	a [ 12 ] = -b [ 12 ] + b [ 15 ];
	a [ 13 ] = -b [ 13 ] + b [ 14 ];
	a [ 14 ] = b [ 13 ] + b [ 14 ];
	a [ 15 ] = b [ 12 ] + b [ 15 ];
	a [ 16 ] = b [ 16 ];
	a [ 17 ] = b [ 17 ];
	a [ 18 ] = vp9_round14 ( -b [ 18 ] * vp9_c8 + b [ 29 ] * vp9_c24 );
	a [ 29 ] = vp9_round14 ( b [ 18 ] * vp9_c24 + b [ 29 ] * vp9_c8 );
	a [ 19 ] = vp9_round14 ( -b [ 19 ] * vp9_c8 + b [ 28 ] * vp9_c24 );
	a [ 28 ] = vp9_round14 ( b [ 19 ] * vp9_c24 + b [ 28 ] * vp9_c8 );
	a [ 20 ] = vp9_round14 ( -b [ 20 ] * vp9_c24 - b [ 27 ] * vp9_c8 );
	a [ 27 ] = vp9_round14 ( -b [ 20 ] * vp9_c8 + b [ 27 ] * vp9_c24 );
	a [ 21 ] = vp9_round14 ( -b [ 21 ] * vp9_c24 - b [ 26 ] * vp9_c8 );
	a [ 26 ] = vp9_round14 ( -b [ 21 ] * vp9_c8 + b [ 26 ] * vp9_c24 );
	a [ 22 ] = b [ 22 ];
	a [ 23 ] = b [ 23 ];
	a [ 24 ] = b [ 24 ];
	a [ 25 ] = b [ 25 ];
	a [ 30 ] = b [ 30 ];
	a [ 31 ] = b [ 31 ];

	for ( int32_t i = 0; i < 4; i++ ) {
		b [ i ] = a [ i ] + a [ 7 - i ];
		b [ 7 - i ] = a [ i ] - a [ 7 - i ];
	}

	b [ 8 ] = a [ 8 ];
	b [ 9 ] = a [ 9 ];
	b [ 10 ] = vp9_round14 ( ( static_cast < int64_t > ( -a [ 10 ] ) + a [ 13 ] ) * vp9_c16 );
	b [ 13 ] = vp9_round14 ( ( static_cast < int64_t > ( a [ 10 ] ) + a [ 13 ] ) * vp9_c16 );
	b [ 11 ] = vp9_round14 ( ( static_cast < int64_t > ( -a [ 11 ] ) + a [ 12 ] ) * vp9_c16 );
	b [ 12 ] = vp9_round14 ( ( static_cast < int64_t > ( a [ 11 ] ) + a [ 12 ] ) * vp9_c16 );
	b [ 14 ] = a [ 14 ];
	b [ 15 ] = a [ 15 ];

	for ( int32_t i = 0; i < 4; i++ ) {
		b [ 16 + i ] = a [ 16 + i ] + a [ 23 - i ];
		b [ 23 - i ] = a [ 16 + i ] - a [ 23 - i ];
		b [ 24 + i ] = -a [ 24 + i ] + a [ 31 - i ];
		b [ 31 - i ] = a [ 24 + i ] + a [ 31 - i ];
	}

	for ( int32_t i = 0; i < 8; i++ ) {
		a [ i ] = b [ i ] + b [ 15 - i ];
		a [ 15 - i ] = b [ i ] - b [ 15 - i ];
	}

	for ( int32_t i = 16; i < 20; i++ )
		a [ i ] = b [ i ];

	for ( int32_t i = 0; i < 4; i++ ) {
		a [ 20 + i ] = vp9_round14 ( ( static_cast < int64_t > ( -b [ 20 + i ] ) + b [ 27 - i ] ) * vp9_c16 );
		a [ 27 - i ] = vp9_round14 ( ( static_cast < int64_t > ( b [ 20 + i ] ) + b [ 27 - i ] ) * vp9_c16 );
	}

	for ( int32_t i = 28; i < 32; i++ )
		a [ i ] = b [ i ];

	for ( int32_t i = 0; i < 16; i++ ) {
		out [ i ] = a [ i ] + a [ 31 - i ];
		out [ 31 - i ] = a [ i ] - a [ 31 - i ];
	}
}

void media::vp9_walsh_add ( const int32_t* in, uint16_t* out, int32_t stride, int32_t depth ) {
	int32_t middle [ 16 ];
	int32_t top = ( 1 << depth ) - 1;

	for ( int32_t i = 0; i < 4; i++ ) {
		int64_t a = in [ i * 4 ] >> 2;
		int64_t c = in [ i * 4 + 1 ] >> 2;
		int64_t d = in [ i * 4 + 2 ] >> 2;
		int64_t b = in [ i * 4 + 3 ] >> 2;

		a += c;
		d -= b;

		int64_t e = ( a - d ) >> 1;

		b = e - b;
		c = e - c;
		a -= b;
		d += c;
		middle [ i * 4 ] = static_cast < int32_t > ( a );
		middle [ i * 4 + 1 ] = static_cast < int32_t > ( b );
		middle [ i * 4 + 2 ] = static_cast < int32_t > ( c );
		middle [ i * 4 + 3 ] = static_cast < int32_t > ( d );
	}

	for ( int32_t i = 0; i < 4; i++ ) {
		int64_t a = middle [ i ];
		int64_t c = middle [ 4 + i ];
		int64_t d = middle [ 8 + i ];
		int64_t b = middle [ 12 + i ];

		a += c;
		d -= b;

		int64_t e = ( a - d ) >> 1;

		b = e - b;
		c = e - c;
		a -= b;
		d += c;

		const int64_t values [ 4 ] = { a, b, c, d };

		for ( int32_t j = 0; j < 4; j++ ) {
			int64_t pixel = out [ j * stride + i ] + values [ j ];

			out [ j * stride + i ] = static_cast < uint16_t > ( pixel < 0 ? 0 : pixel > top ? top : pixel );
		}
	}
}

void media::vp9_inverse_add ( const int32_t* in, int32_t size, int32_t type, uint16_t* out, int32_t stride, int32_t depth ) {
	int32_t middle [ 32 * 32 ];
	int32_t line [ 32 ];
	int32_t result [ 32 ];
	int32_t count = 4 << size;
	int32_t shift = size == 0 ? 4 : size == 1 ? 5 : 6;
	int32_t top = ( 1 << depth ) - 1;
	bool row_adst = type == 2 || type == 3;
	bool column_adst = type == 1 || type == 3;

	for ( int32_t i = 0; i < count; i++ ) {
		const int32_t* row = in + i * count;
		int32_t* into = middle + i * count;

		if ( size == 0 )
			row_adst ? vp9_iadst4 ( row, into ) : vp9_idct4 ( row, into );
		else if ( size == 1 )
			row_adst ? vp9_iadst8 ( row, into ) : vp9_idct8 ( row, into );
		else if ( size == 2 )
			row_adst ? vp9_iadst16 ( row, into ) : vp9_idct16 ( row, into );
		else
			vp9_idct32 ( row, into );
	}

	for ( int32_t i = 0; i < count; i++ ) {
		for ( int32_t j = 0; j < count; j++ )
			line [ j ] = middle [ j * count + i ];

		if ( size == 0 )
			column_adst ? vp9_iadst4 ( line, result ) : vp9_idct4 ( line, result );
		else if ( size == 1 )
			column_adst ? vp9_iadst8 ( line, result ) : vp9_idct8 ( line, result );
		else if ( size == 2 )
			column_adst ? vp9_iadst16 ( line, result ) : vp9_idct16 ( line, result );
		else
			vp9_idct32 ( line, result );

		for ( int32_t j = 0; j < count; j++ ) {
			int32_t pixel = out [ j * stride + i ] + ( ( result [ j ] + ( 1 << ( shift - 1 ) ) ) >> shift );

			out [ j * stride + i ] = static_cast < uint16_t > ( pixel < 0 ? 0 : pixel > top ? top : pixel );
		}
	}
}