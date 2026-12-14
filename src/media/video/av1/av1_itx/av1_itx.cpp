#include "media/video/av1/av1_itx/av1_itx.h"
#include "media/video/av1/av1_tables/av1_tables.h"
#include "media/video/av1/av1_state/av1_state.h"
#include "base/math/math.h"

int64_t media::av1_round_shift ( int64_t value, int32_t bits ) {
	if ( bits <= 0 )
		return value;

	return ( value + ( static_cast < int64_t > ( 1 ) << ( bits - 1 ) ) ) >> bits;
}

int32_t media::av1_cos128 ( int32_t angle ) {
	int32_t a = angle & 255;

	if ( a == 64 || a == 192 )
		return 0;

	if ( a < 64 )
		return av1_cospi [ a ];

	if ( a <= 128 )
		return -av1_cospi [ 128 - a ];

	if ( a < 192 )
		return -av1_cospi [ a - 128 ];

	return av1_cospi [ 256 - a ];
}

int32_t media::av1_sin128 ( int32_t angle ) {
	return av1_cos128 ( angle - 64 );
}

int32_t media::av1_reverse_bits ( int32_t bits, int32_t value ) {
	int32_t result = 0;

	for ( int32_t i = 0; i < bits; i++ )
		if ( value & ( 1 << i ) )
			result |= 1 << ( bits - 1 - i );

	return result;
}

void media::av1_butterfly ( int32_t* t, int32_t a, int32_t b, int32_t angle, bool flip ) {
	int64_t x = static_cast < int64_t > ( t [ a ] ) * av1_cos128 ( angle ) - static_cast < int64_t > ( t [ b ] ) * av1_sin128 ( angle );
	int64_t y = static_cast < int64_t > ( t [ a ] ) * av1_sin128 ( angle ) + static_cast < int64_t > ( t [ b ] ) * av1_cos128 ( angle );

	t [ a ] = static_cast < int32_t > ( av1_round_shift ( x, 12 ) );
	t [ b ] = static_cast < int32_t > ( av1_round_shift ( y, 12 ) );

	if ( flip ) {
		int32_t swap = t [ a ];

		t [ a ] = t [ b ];
		t [ b ] = swap;
	}
}

void media::av1_hadamard ( const int32_t* range, int32_t* t, int32_t a, int32_t b, bool flip ) {
	if ( flip ) {
		int32_t swap = a;

		a = b;
		b = swap;
	}

	int32_t x = t [ a ];
	int32_t y = t [ b ];

	t [ a ] = base::clamp ( x + y, range [ 0 ], range [ 1 ] );
	t [ b ] = base::clamp ( x - y, range [ 0 ], range [ 1 ] );
}

void media::av1_idct ( const int32_t* range, int32_t* t, int32_t n ) {
	int32_t count = 1 << n;
	int32_t copy [ 64 ] = { };

	for ( int32_t i = 0; i < count; i++ )
		copy [ i ] = t [ i ];

	for ( int32_t i = 0; i < count; i++ )
		t [ i ] = copy [ av1_reverse_bits ( n, i ) ];

	if ( n == 6 )
		for ( int32_t i = 0; i < 16; i++ )
			av1_butterfly ( t, 32 + i, 63 - i, 63 - 4 * av1_reverse_bits ( 4, i ), false );

	if ( n >= 5 )
		for ( int32_t i = 0; i < 8; i++ )
			av1_butterfly ( t, 16 + i, 31 - i, 6 + ( av1_reverse_bits ( 3, 7 - i ) << 3 ), false );

	if ( n == 6 )
		for ( int32_t i = 0; i < 16; i++ )
			av1_hadamard ( range, t,32 + i * 2, 33 + i * 2, i & 1 );

	if ( n >= 4 )
		for ( int32_t i = 0; i < 4; i++ )
			av1_butterfly ( t, 8 + i, 15 - i, 12 + ( av1_reverse_bits ( 2, 3 - i ) << 4 ), false );

	if ( n >= 5 )
		for ( int32_t i = 0; i < 8; i++ )
			av1_hadamard ( range, t,16 + 2 * i, 17 + 2 * i, i & 1 );

	if ( n == 6 )
		for ( int32_t i = 0; i < 4; i++ )
			for ( int32_t j = 0; j < 2; j++ )
				av1_butterfly ( t, 62 - i * 4 - j, 33 + i * 4 + j, 60 - 16 * av1_reverse_bits ( 2, i ) + 64 * j, true );

	if ( n >= 3 )
		for ( int32_t i = 0; i < 2; i++ )
			av1_butterfly ( t, 4 + i, 7 - i, 56 - 32 * i, false );

	if ( n >= 4 )
		for ( int32_t i = 0; i < 4; i++ )
			av1_hadamard ( range, t,8 + 2 * i, 9 + 2 * i, i & 1 );

	if ( n >= 5 )
		for ( int32_t i = 0; i < 2; i++ )
			for ( int32_t j = 0; j < 2; j++ )
				av1_butterfly ( t, 30 - 4 * i - j, 17 + 4 * i + j, 24 + ( j << 6 ) + ( ( 1 - i ) << 5 ), true );

	if ( n == 6 )
		for ( int32_t i = 0; i < 8; i++ )
			for ( int32_t j = 0; j < 2; j++ )
				av1_hadamard ( range, t,32 + i * 4 + j, 35 + i * 4 - j, i & 1 );

	for ( int32_t i = 0; i < 2; i++ )
		av1_butterfly ( t, 2 * i, 2 * i + 1, 32 + 16 * i, i == 0 );

	if ( n >= 3 )
		for ( int32_t i = 0; i < 2; i++ )
			av1_hadamard ( range, t,4 + 2 * i, 5 + 2 * i, i != 0 );

	if ( n >= 4 )
		for ( int32_t i = 0; i < 2; i++ )
			av1_butterfly ( t, 14 - i, 9 + i, 48 + 64 * i, true );

	if ( n >= 5 )
		for ( int32_t i = 0; i < 4; i++ )
			for ( int32_t j = 0; j < 2; j++ )
				av1_hadamard ( range, t,16 + 4 * i + j, 19 + 4 * i - j, i & 1 );

	if ( n == 6 )
		for ( int32_t i = 0; i < 2; i++ )
			for ( int32_t j = 0; j < 4; j++ )
				av1_butterfly ( t, 61 - i * 8 - j, 34 + i * 8 + j, 56 - i * 32 + ( j >> 1 ) * 64, true );

	for ( int32_t i = 0; i < 2; i++ )
		av1_hadamard ( range, t,i, 3 - i, false );

	if ( n >= 3 )
		av1_butterfly ( t, 6, 5, 32, true );

	if ( n >= 4 )
		for ( int32_t i = 0; i < 2; i++ )
			for ( int32_t j = 0; j < 2; j++ )
				av1_hadamard ( range, t,8 + 4 * i + j, 11 + 4 * i - j, i != 0 );

	if ( n >= 5 )
		for ( int32_t i = 0; i < 4; i++ )
			av1_butterfly ( t, 29 - i, 18 + i, 48 + ( i >> 1 ) * 64, true );

	if ( n == 6 )
		for ( int32_t i = 0; i < 4; i++ )
			for ( int32_t j = 0; j < 4; j++ )
				av1_hadamard ( range, t,32 + 8 * i + j, 39 + 8 * i - j, i & 1 );

	if ( n >= 3 )
		for ( int32_t i = 0; i < 4; i++ )
			av1_hadamard ( range, t,i, 7 - i, false );

	if ( n >= 4 )
		for ( int32_t i = 0; i < 2; i++ )
			av1_butterfly ( t, 13 - i, 10 + i, 32, true );

	if ( n >= 5 )
		for ( int32_t i = 0; i < 2; i++ )
			for ( int32_t j = 0; j < 4; j++ )
				av1_hadamard ( range, t,16 + i * 8 + j, 23 + i * 8 - j, i != 0 );

	if ( n == 6 )
		for ( int32_t i = 0; i < 8; i++ )
			av1_butterfly ( t, 59 - i, 36 + i, i < 4 ? 48 : 112, true );

	if ( n >= 4 )
		for ( int32_t i = 0; i < 8; i++ )
			av1_hadamard ( range, t,i, 15 - i, false );

	if ( n >= 5 )
		for ( int32_t i = 0; i < 4; i++ )
			av1_butterfly ( t, 27 - i, 20 + i, 32, true );

	if ( n == 6 ) {
		for ( int32_t i = 0; i < 8; i++ ) {
			av1_hadamard ( range, t,32 + i, 47 - i, false );
			av1_hadamard ( range, t,48 + i, 63 - i, true );
		}
	}

	if ( n >= 5 )
		for ( int32_t i = 0; i < 16; i++ )
			av1_hadamard ( range, t,i, 31 - i, false );

	if ( n == 6 )
		for ( int32_t i = 0; i < 8; i++ )
			av1_butterfly ( t, 55 - i, 40 + i, 32, true );

	if ( n == 6 )
		for ( int32_t i = 0; i < 32; i++ )
			av1_hadamard ( range, t,i, 63 - i, false );
}

void media::av1_iadst4 ( int32_t* t ) {
	constexpr int64_t sinpi [ 5 ] = { 0, 1321, 2482, 3344, 3803 };
	int64_t x0 = t [ 0 ];
	int64_t x1 = t [ 1 ];
	int64_t x2 = t [ 2 ];
	int64_t x3 = t [ 3 ];
	int64_t s0 = sinpi [ 1 ] * x0;
	int64_t s1 = sinpi [ 2 ] * x0;
	int64_t s2 = sinpi [ 3 ] * x1;
	int64_t s3 = sinpi [ 4 ] * x2;
	int64_t s4 = sinpi [ 1 ] * x2;
	int64_t s5 = sinpi [ 2 ] * x3;
	int64_t s6 = sinpi [ 4 ] * x3;
	int64_t s7 = ( x0 - x2 ) + x3;

	s0 = s0 + s3;
	s1 = s1 - s4;
	s3 = s2;
	s2 = sinpi [ 3 ] * s7;
	s0 = s0 + s5;
	s1 = s1 - s6;
	x0 = s0 + s3;
	x1 = s1 + s3;
	x2 = s2;
	x3 = s0 + s1;
	x3 = x3 - s3;
	t [ 0 ] = static_cast < int32_t > ( av1_round_shift ( x0, 12 ) );
	t [ 1 ] = static_cast < int32_t > ( av1_round_shift ( x1, 12 ) );
	t [ 2 ] = static_cast < int32_t > ( av1_round_shift ( x2, 12 ) );
	t [ 3 ] = static_cast < int32_t > ( av1_round_shift ( x3, 12 ) );
}

void media::av1_iadst8 ( const int32_t* range, int32_t* t ) {
	constexpr int32_t order [ 8 ] = { 7, 0, 5, 2, 3, 4, 1, 6 };
	int32_t a [ 8 ] = { };
	int32_t b [ 8 ] = { };

	for ( int32_t i = 0; i < 8; i++ )
		a [ i ] = t [ order [ i ] ];

	for ( int32_t i = 0; i < 4; i++ ) {
		int32_t k = 4 + 16 * i;
		int64_t c = av1_cospi [ k ];
		int64_t s = av1_cospi [ 64 - k ];

		b [ 2 * i ] = static_cast < int32_t > ( av1_round_shift ( c * a [ 2 * i ] + s * a [ 2 * i + 1 ], 12 ) );
		b [ 2 * i + 1 ] = static_cast < int32_t > ( av1_round_shift ( s * a [ 2 * i ] - c * a [ 2 * i + 1 ], 12 ) );
	}

	for ( int32_t i = 0; i < 4; i++ ) {
		a [ i ] = base::clamp ( b [ i ] + b [ i + 4 ], range [ 0 ], range [ 1 ] );
		a [ i + 4 ] = base::clamp ( b [ i ] - b [ i + 4 ], range [ 0 ], range [ 1 ] );
	}

	int64_t c16 = av1_cospi [ 16 ];
	int64_t c48 = av1_cospi [ 48 ];

	b [ 0 ] = a [ 0 ];
	b [ 1 ] = a [ 1 ];
	b [ 2 ] = a [ 2 ];
	b [ 3 ] = a [ 3 ];
	b [ 4 ] = static_cast < int32_t > ( av1_round_shift ( c16 * a [ 4 ] + c48 * a [ 5 ], 12 ) );
	b [ 5 ] = static_cast < int32_t > ( av1_round_shift ( c48 * a [ 4 ] - c16 * a [ 5 ], 12 ) );
	b [ 6 ] = static_cast < int32_t > ( av1_round_shift ( -c48 * a [ 6 ] + c16 * a [ 7 ], 12 ) );
	b [ 7 ] = static_cast < int32_t > ( av1_round_shift ( c16 * a [ 6 ] + c48 * a [ 7 ], 12 ) );
	a [ 0 ] = base::clamp ( b [ 0 ] + b [ 2 ], range [ 0 ], range [ 1 ] );
	a [ 1 ] = base::clamp ( b [ 1 ] + b [ 3 ], range [ 0 ], range [ 1 ] );
	a [ 2 ] = base::clamp ( b [ 0 ] - b [ 2 ], range [ 0 ], range [ 1 ] );
	a [ 3 ] = base::clamp ( b [ 1 ] - b [ 3 ], range [ 0 ], range [ 1 ] );
	a [ 4 ] = base::clamp ( b [ 4 ] + b [ 6 ], range [ 0 ], range [ 1 ] );
	a [ 5 ] = base::clamp ( b [ 5 ] + b [ 7 ], range [ 0 ], range [ 1 ] );
	a [ 6 ] = base::clamp ( b [ 4 ] - b [ 6 ], range [ 0 ], range [ 1 ] );
	a [ 7 ] = base::clamp ( b [ 5 ] - b [ 7 ], range [ 0 ], range [ 1 ] );

	int64_t c32 = av1_cospi [ 32 ];

	b [ 0 ] = a [ 0 ];
	b [ 1 ] = a [ 1 ];
	b [ 2 ] = static_cast < int32_t > ( av1_round_shift ( c32 * a [ 2 ] + c32 * a [ 3 ], 12 ) );
	b [ 3 ] = static_cast < int32_t > ( av1_round_shift ( c32 * a [ 2 ] - c32 * a [ 3 ], 12 ) );
	b [ 4 ] = a [ 4 ];
	b [ 5 ] = a [ 5 ];
	b [ 6 ] = static_cast < int32_t > ( av1_round_shift ( c32 * a [ 6 ] + c32 * a [ 7 ], 12 ) );
	b [ 7 ] = static_cast < int32_t > ( av1_round_shift ( c32 * a [ 6 ] - c32 * a [ 7 ], 12 ) );
	t [ 0 ] = b [ 0 ];
	t [ 1 ] = -b [ 4 ];
	t [ 2 ] = b [ 6 ];
	t [ 3 ] = -b [ 2 ];
	t [ 4 ] = b [ 3 ];
	t [ 5 ] = -b [ 7 ];
	t [ 6 ] = b [ 5 ];
	t [ 7 ] = -b [ 1 ];
}

void media::av1_iadst16 ( const int32_t* range, int32_t* t ) {
	constexpr int32_t order [ 16 ] = { 15, 0, 13, 2, 11, 4, 9, 6, 7, 8, 5, 10, 3, 12, 1, 14 };
	int32_t a [ 16 ] = { };
	int32_t b [ 16 ] = { };

	for ( int32_t i = 0; i < 16; i++ )
		a [ i ] = t [ order [ i ] ];

	for ( int32_t i = 0; i < 8; i++ ) {
		int32_t k = 2 + 8 * i;
		int64_t c = av1_cospi [ k ];
		int64_t s = av1_cospi [ 64 - k ];

		b [ 2 * i ] = static_cast < int32_t > ( av1_round_shift ( c * a [ 2 * i ] + s * a [ 2 * i + 1 ], 12 ) );
		b [ 2 * i + 1 ] = static_cast < int32_t > ( av1_round_shift ( s * a [ 2 * i ] - c * a [ 2 * i + 1 ], 12 ) );
	}

	for ( int32_t i = 0; i < 8; i++ ) {
		a [ i ] = base::clamp ( b [ i ] + b [ i + 8 ], range [ 0 ], range [ 1 ] );
		a [ i + 8 ] = base::clamp ( b [ i ] - b [ i + 8 ], range [ 0 ], range [ 1 ] );
	}

	for ( int32_t i = 0; i < 8; i++ )
		b [ i ] = a [ i ];

	int64_t c8 = av1_cospi [ 8 ];
	int64_t c56 = av1_cospi [ 56 ];
	int64_t c40 = av1_cospi [ 40 ];
	int64_t c24 = av1_cospi [ 24 ];

	b [ 8 ] = static_cast < int32_t > ( av1_round_shift ( c8 * a [ 8 ] + c56 * a [ 9 ], 12 ) );
	b [ 9 ] = static_cast < int32_t > ( av1_round_shift ( c56 * a [ 8 ] - c8 * a [ 9 ], 12 ) );
	b [ 10 ] = static_cast < int32_t > ( av1_round_shift ( c40 * a [ 10 ] + c24 * a [ 11 ], 12 ) );
	b [ 11 ] = static_cast < int32_t > ( av1_round_shift ( c24 * a [ 10 ] - c40 * a [ 11 ], 12 ) );
	b [ 12 ] = static_cast < int32_t > ( av1_round_shift ( -c56 * a [ 12 ] + c8 * a [ 13 ], 12 ) );
	b [ 13 ] = static_cast < int32_t > ( av1_round_shift ( c8 * a [ 12 ] + c56 * a [ 13 ], 12 ) );
	b [ 14 ] = static_cast < int32_t > ( av1_round_shift ( -c24 * a [ 14 ] + c40 * a [ 15 ], 12 ) );
	b [ 15 ] = static_cast < int32_t > ( av1_round_shift ( c40 * a [ 14 ] + c24 * a [ 15 ], 12 ) );

	for ( int32_t g = 0; g < 2; g++ ) {
		int32_t o = g * 8;

		for ( int32_t i = 0; i < 4; i++ ) {
			a [ o + i ] = base::clamp ( b [ o + i ] + b [ o + i + 4 ], range [ 0 ], range [ 1 ] );
			a [ o + i + 4 ] = base::clamp ( b [ o + i ] - b [ o + i + 4 ], range [ 0 ], range [ 1 ] );
		}
	}

	int64_t c16 = av1_cospi [ 16 ];
	int64_t c48 = av1_cospi [ 48 ];

	for ( int32_t g = 0; g < 2; g++ ) {
		int32_t o = g * 8;

		b [ o + 0 ] = a [ o + 0 ];
		b [ o + 1 ] = a [ o + 1 ];
		b [ o + 2 ] = a [ o + 2 ];
		b [ o + 3 ] = a [ o + 3 ];
		b [ o + 4 ] = static_cast < int32_t > ( av1_round_shift ( c16 * a [ o + 4 ] + c48 * a [ o + 5 ], 12 ) );
		b [ o + 5 ] = static_cast < int32_t > ( av1_round_shift ( c48 * a [ o + 4 ] - c16 * a [ o + 5 ], 12 ) );
		b [ o + 6 ] = static_cast < int32_t > ( av1_round_shift ( -c48 * a [ o + 6 ] + c16 * a [ o + 7 ], 12 ) );
		b [ o + 7 ] = static_cast < int32_t > ( av1_round_shift ( c16 * a [ o + 6 ] + c48 * a [ o + 7 ], 12 ) );
	}

	for ( int32_t g = 0; g < 4; g++ ) {
		int32_t o = g * 4;

		a [ o + 0 ] = base::clamp ( b [ o + 0 ] + b [ o + 2 ], range [ 0 ], range [ 1 ] );
		a [ o + 1 ] = base::clamp ( b [ o + 1 ] + b [ o + 3 ], range [ 0 ], range [ 1 ] );
		a [ o + 2 ] = base::clamp ( b [ o + 0 ] - b [ o + 2 ], range [ 0 ], range [ 1 ] );
		a [ o + 3 ] = base::clamp ( b [ o + 1 ] - b [ o + 3 ], range [ 0 ], range [ 1 ] );
	}

	int64_t c32 = av1_cospi [ 32 ];

	for ( int32_t g = 0; g < 4; g++ ) {
		int32_t o = g * 4;

		b [ o + 0 ] = a [ o + 0 ];
		b [ o + 1 ] = a [ o + 1 ];
		b [ o + 2 ] = static_cast < int32_t > ( av1_round_shift ( c32 * a [ o + 2 ] + c32 * a [ o + 3 ], 12 ) );
		b [ o + 3 ] = static_cast < int32_t > ( av1_round_shift ( c32 * a [ o + 2 ] - c32 * a [ o + 3 ], 12 ) );
	}

	constexpr int32_t output [ 16 ] = { 0, 8, 12, 4, 6, 14, 10, 2, 3, 11, 15, 7, 5, 13, 9, 1 };

	for ( int32_t i = 0; i < 16; i++ )
		t [ i ] = i & 1 ? -b [ output [ i ] ] : b [ output [ i ] ];
}

void media::av1_iidentity ( int32_t* t, int32_t n ) {
	int32_t count = 1 << n;

	for ( int32_t i = 0; i < count; i++ ) {
		if ( n == 2 )
			t [ i ] = static_cast < int32_t > ( av1_round_shift ( static_cast < int64_t > ( t [ i ] ) * 5793, 12 ) );
		else if ( n == 3 )
			t [ i ] = t [ i ] * 2;
		else if ( n == 4 )
			t [ i ] = static_cast < int32_t > ( av1_round_shift ( static_cast < int64_t > ( t [ i ] ) * 11586, 12 ) );
		else
			t [ i ] = t [ i ] * 4;
	}
}

void media::av1_transform_1d ( const int32_t* range, int32_t* t, int32_t n, int32_t kind ) {
	if ( kind == 0 )
		av1_idct ( range, t, n );
	else if ( kind == 3 )
		av1_iidentity ( t, n );
	else if ( n == 2 )
		av1_iadst4 ( t );
	else if ( n == 3 )
		av1_iadst8 ( range, t );
	else
		av1_iadst16 ( range, t );
}

void media::av1_inverse_wht ( const int32_t* in, int32_t* out ) {
	int32_t middle [ 16 ] = { };

	for ( int32_t i = 0; i < 4; i++ ) {
		int32_t a = in [ 4 * 0 + i ] >> 2;
		int32_t c = in [ 4 * 1 + i ] >> 2;
		int32_t d = in [ 4 * 2 + i ] >> 2;
		int32_t b = in [ 4 * 3 + i ] >> 2;

		a += c;
		d -= b;

		int32_t e = ( a - d ) >> 1;

		b = e - b;
		c = e - c;
		a -= b;
		d += c;
		middle [ i * 4 + 0 ] = a;
		middle [ i * 4 + 1 ] = b;
		middle [ i * 4 + 2 ] = c;
		middle [ i * 4 + 3 ] = d;
	}

	for ( int32_t i = 0; i < 4; i++ ) {
		int32_t a = middle [ 4 * 0 + i ];
		int32_t c = middle [ 4 * 1 + i ];
		int32_t d = middle [ 4 * 2 + i ];
		int32_t b = middle [ 4 * 3 + i ];

		a += c;
		d -= b;

		int32_t e = ( a - d ) >> 1;

		b = e - b;
		c = e - c;
		a -= b;
		d += c;
		out [ 0 * 4 + i ] = a;
		out [ 1 * 4 + i ] = b;
		out [ 2 * 4 + i ] = c;
		out [ 3 * 4 + i ] = d;
	}
}

void media::av1_inverse_transform ( const int32_t* in, int32_t* out, int32_t size, int32_t type, int32_t depth, bool lossless ) {
	constexpr uint8_t columns [ 16 ] = { 0, 1, 0, 1, 2, 0, 2, 1, 2, 3, 0, 3, 1, 3, 2, 3 };
	constexpr uint8_t rows [ 16 ] = { 0, 0, 1, 1, 0, 2, 2, 2, 1, 3, 3, 0, 3, 1, 3, 2 };
	constexpr uint8_t row_shifts [ 19 ] = { 0, 1, 2, 2, 2, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2 };

	if ( lossless ) {
		av1_inverse_wht ( in, out );

		return;
	}

	int32_t w = av1_tx_wide [ size ];
	int32_t h = av1_tx_high [ size ];
	int32_t log2w = av1_tx_wide_log2 [ size ];
	int32_t log2h = av1_tx_high_log2 [ size ];
	int32_t coded_w = base::least ( w, 32 );
	int32_t coded_h = base::least ( h, 32 );
	bool rect = log2w - log2h == 1 || log2h - log2w == 1;
	int32_t row_kind = rows [ type ];
	int32_t column_kind = columns [ type ];
	bool flip_lr = row_kind == 2;
	bool flip_ud = column_kind == 2;
	int64_t row_low = -( static_cast < int64_t > ( 1 ) << ( depth + 7 ) );
	int64_t row_high = ( static_cast < int64_t > ( 1 ) << ( depth + 7 ) ) - 1;
	int32_t column_bits = base::most ( depth + 6, 16 );
	int64_t column_low = -( static_cast < int64_t > ( 1 ) << ( column_bits - 1 ) );
	int64_t column_high = ( static_cast < int64_t > ( 1 ) << ( column_bits - 1 ) ) - 1;
	int32_t row_shift = row_shifts [ size ];
	int32_t row_range [ 2 ] = { static_cast < int32_t > ( row_low ), static_cast < int32_t > ( row_high ) };
	int32_t column_range [ 2 ] = { static_cast < int32_t > ( column_low ), static_cast < int32_t > ( column_high ) };
	int32_t line [ 64 ] = { };
	int32_t* rows_out = out;
	int32_t flipped [ 64 * 64 ];

	if ( flip_lr )
		rows_out = flipped;

	bool dc_only = row_kind == 0 && column_kind == 0;

	for ( int32_t i = 1; dc_only && i < coded_w * coded_h; i++ )
		dc_only = in [ i ] == 0;

	for ( int32_t r = 0; r < h; r++ ) {
		bool empty = r >= coded_h;

		if ( !empty ) {
			empty = true;

			for ( int32_t c = 0; empty && c < coded_w; c++ )
				empty = in [ c * coded_h + r ] == 0;
		}

		if ( empty ) {
			for ( int32_t c = 0; c < w; c++ )
				rows_out [ r * w + c ] = 0;

			continue;
		}

		for ( int32_t c = 0; c < w; c++ ) {
			int64_t value = r < coded_h && c < coded_w ? in [ c * coded_h + r ] : 0;

			if ( rect )
				value = av1_round_shift ( value * 2896, 12 );

			line [ c ] = static_cast < int32_t > ( base::clamp ( value, row_low, row_high ) );
		}

		av1_transform_1d ( row_range, line, log2w, row_kind );

		for ( int32_t c = 0; c < w; c++ )
			rows_out [ r * w + c ] = static_cast < int32_t > ( av1_round_shift ( line [ c ], row_shift ) );
	}

	for ( int32_t c = 0; c < w; c++ ) {
		int32_t source = flip_lr ? w - 1 - c : c;

		for ( int32_t r = 0; r < h; r++ )
			line [ r ] = static_cast < int32_t > ( base::clamp ( static_cast < int64_t > ( rows_out [ r * w + source ] ), column_low, column_high ) );

		av1_transform_1d ( column_range, line, log2h, column_kind );

		for ( int32_t r = 0; r < h; r++ )
			line [ r ] = static_cast < int32_t > ( av1_round_shift ( line [ r ], 4 ) );

		for ( int32_t r = 0; r < h; r++ )
			out [ r * w + c ] = flip_ud ? line [ h - 1 - r ] : line [ r ];

		if ( dc_only ) {
			for ( int32_t r = 0; r < h; r++ )
				for ( int32_t k = 1; k < w; k++ )
					out [ r * w + k ] = out [ r * w ];

			return;
		}
	}
}