#include "media/video/vp8_predict/vp8_predict.h"

uint8_t media::vp8_clip ( int32_t value ) {
	return static_cast < uint8_t > ( value < 0 ? 0 : value > 255 ? 255 : value );
}

uint8_t media::vp8_avg2 ( int32_t a, int32_t b ) {
	return static_cast < uint8_t > ( ( a + b + 1 ) >> 1 );
}

uint8_t media::vp8_avg3 ( int32_t a, int32_t b, int32_t c ) {
	return static_cast < uint8_t > ( ( a + 2 * b + c + 2 ) >> 2 );
}

void media::vp8_predict_square ( uint8_t* at, int32_t stride, int32_t size, int32_t mode, bool top, bool left ) {
	const uint8_t* above = at - stride;
	int32_t corner = above [ -1 ];

	if ( mode == 0 ) {
		int32_t sum = 0;
		int32_t shift = size == 16 ? 3 : 2;
		int32_t value = 128;

		for ( int32_t i = 0; i < size; i++ ) {
			sum += top ? above [ i ] : 0;
			sum += left ? at [ i * stride - 1 ] : 0;
		}

		if ( top && left )
			value = ( sum + size ) >> ( shift + 2 );
		else if ( top || left )
			value = ( sum + ( size >> 1 ) ) >> ( shift + 1 );

		for ( int32_t y = 0; y < size; y++ )
			for ( int32_t x = 0; x < size; x++ )
				at [ y * stride + x ] = static_cast < uint8_t > ( value );

		return;
	}

	for ( int32_t y = 0; y < size; y++ ) {
		int32_t side = at [ y * stride - 1 ];

		for ( int32_t x = 0; x < size; x++ )
			at [ y * stride + x ] = mode == 1 ? above [ x ] : mode == 2 ? static_cast < uint8_t > ( side ) : vp8_clip ( side + above [ x ] - corner );
	}
}

void media::vp8_predict_sub ( uint8_t* at, int32_t stride, int32_t mode, const uint8_t* above, const uint8_t* side, uint8_t corner ) {
	uint8_t b [ 4 ] [ 4 ];
	const uint8_t* a = above;
	const uint8_t* l = side;
	int32_t p = corner;
	int32_t e [ 9 ] = { l [ 3 ], l [ 2 ], l [ 1 ], l [ 0 ], p, a [ 0 ], a [ 1 ], a [ 2 ], a [ 3 ] };

	if ( mode == 0 ) {
		int32_t sum = 4;

		for ( int32_t i = 0; i < 4; i++ )
			sum += a [ i ] + l [ i ];

		for ( int32_t r = 0; r < 4; r++ )
			for ( int32_t c = 0; c < 4; c++ )
				b [ r ] [ c ] = static_cast < uint8_t > ( sum >> 3 );
	} else if ( mode == 1 ) {
		for ( int32_t r = 0; r < 4; r++ )
			for ( int32_t c = 0; c < 4; c++ )
				b [ r ] [ c ] = vp8_clip ( l [ r ] + a [ c ] - p );
	} else if ( mode == 2 ) {
		for ( int32_t c = 0; c < 4; c++ ) {
			uint8_t value = vp8_avg3 ( c == 0 ? p : a [ c - 1 ], a [ c ], a [ c + 1 ] );

			for ( int32_t r = 0; r < 4; r++ )
				b [ r ] [ c ] = value;
		}
	} else if ( mode == 3 ) {
		for ( int32_t r = 0; r < 4; r++ ) {
			uint8_t value = vp8_avg3 ( r == 0 ? p : l [ r - 1 ], l [ r ], r == 3 ? l [ 3 ] : l [ r + 1 ] );

			for ( int32_t c = 0; c < 4; c++ )
				b [ r ] [ c ] = value;
		}
	} else if ( mode == 4 ) {
		for ( int32_t r = 0; r < 4; r++ )
			for ( int32_t c = 0; c < 4; c++ )
				b [ r ] [ c ] = r + c == 6 ? vp8_avg3 ( a [ 6 ], a [ 7 ], a [ 7 ] ) : vp8_avg3 ( a [ r + c ], a [ r + c + 1 ], a [ r + c + 2 ] );
	} else if ( mode == 5 ) {
		for ( int32_t r = 0; r < 4; r++ )
			for ( int32_t c = 0; c < 4; c++ )
				b [ r ] [ c ] = vp8_avg3 ( e [ 3 - r + c ], e [ 4 - r + c ], e [ 5 - r + c ] );
	} else if ( mode == 6 ) {
		b [ 3 ] [ 0 ] = vp8_avg3 ( e [ 1 ], e [ 2 ], e [ 3 ] );
		b [ 2 ] [ 0 ] = vp8_avg3 ( e [ 2 ], e [ 3 ], e [ 4 ] );
		b [ 3 ] [ 1 ] = b [ 1 ] [ 0 ] = vp8_avg3 ( e [ 3 ], e [ 4 ], e [ 5 ] );
		b [ 2 ] [ 1 ] = b [ 0 ] [ 0 ] = vp8_avg2 ( e [ 4 ], e [ 5 ] );
		b [ 3 ] [ 2 ] = b [ 1 ] [ 1 ] = vp8_avg3 ( e [ 4 ], e [ 5 ], e [ 6 ] );
		b [ 2 ] [ 2 ] = b [ 0 ] [ 1 ] = vp8_avg2 ( e [ 5 ], e [ 6 ] );
		b [ 3 ] [ 3 ] = b [ 1 ] [ 2 ] = vp8_avg3 ( e [ 5 ], e [ 6 ], e [ 7 ] );
		b [ 2 ] [ 3 ] = b [ 0 ] [ 2 ] = vp8_avg2 ( e [ 6 ], e [ 7 ] );
		b [ 1 ] [ 3 ] = vp8_avg3 ( e [ 6 ], e [ 7 ], e [ 8 ] );
		b [ 0 ] [ 3 ] = vp8_avg2 ( e [ 7 ], e [ 8 ] );
	} else if ( mode == 7 ) {
		b [ 0 ] [ 0 ] = vp8_avg2 ( a [ 0 ], a [ 1 ] );
		b [ 1 ] [ 0 ] = vp8_avg3 ( a [ 0 ], a [ 1 ], a [ 2 ] );
		b [ 2 ] [ 0 ] = b [ 0 ] [ 1 ] = vp8_avg2 ( a [ 1 ], a [ 2 ] );
		b [ 1 ] [ 1 ] = b [ 3 ] [ 0 ] = vp8_avg3 ( a [ 1 ], a [ 2 ], a [ 3 ] );
		b [ 2 ] [ 1 ] = b [ 0 ] [ 2 ] = vp8_avg2 ( a [ 2 ], a [ 3 ] );
		b [ 3 ] [ 1 ] = b [ 1 ] [ 2 ] = vp8_avg3 ( a [ 2 ], a [ 3 ], a [ 4 ] );
		b [ 2 ] [ 2 ] = b [ 0 ] [ 3 ] = vp8_avg2 ( a [ 3 ], a [ 4 ] );
		b [ 3 ] [ 2 ] = b [ 1 ] [ 3 ] = vp8_avg3 ( a [ 3 ], a [ 4 ], a [ 5 ] );
		b [ 2 ] [ 3 ] = vp8_avg3 ( a [ 4 ], a [ 5 ], a [ 6 ] );
		b [ 3 ] [ 3 ] = vp8_avg3 ( a [ 5 ], a [ 6 ], a [ 7 ] );
	} else if ( mode == 8 ) {
		b [ 3 ] [ 0 ] = vp8_avg2 ( e [ 0 ], e [ 1 ] );
		b [ 3 ] [ 1 ] = vp8_avg3 ( e [ 0 ], e [ 1 ], e [ 2 ] );
		b [ 2 ] [ 0 ] = b [ 3 ] [ 2 ] = vp8_avg2 ( e [ 1 ], e [ 2 ] );
		b [ 2 ] [ 1 ] = b [ 3 ] [ 3 ] = vp8_avg3 ( e [ 1 ], e [ 2 ], e [ 3 ] );
		b [ 2 ] [ 2 ] = b [ 1 ] [ 0 ] = vp8_avg2 ( e [ 2 ], e [ 3 ] );
		b [ 2 ] [ 3 ] = b [ 1 ] [ 1 ] = vp8_avg3 ( e [ 2 ], e [ 3 ], e [ 4 ] );
		b [ 1 ] [ 2 ] = b [ 0 ] [ 0 ] = vp8_avg2 ( e [ 3 ], e [ 4 ] );
		b [ 1 ] [ 3 ] = b [ 0 ] [ 1 ] = vp8_avg3 ( e [ 3 ], e [ 4 ], e [ 5 ] );
		b [ 0 ] [ 2 ] = vp8_avg3 ( e [ 4 ], e [ 5 ], e [ 6 ] );
		b [ 0 ] [ 3 ] = vp8_avg3 ( e [ 5 ], e [ 6 ], e [ 7 ] );
	} else {
		b [ 0 ] [ 0 ] = vp8_avg2 ( l [ 0 ], l [ 1 ] );
		b [ 0 ] [ 1 ] = vp8_avg3 ( l [ 0 ], l [ 1 ], l [ 2 ] );
		b [ 0 ] [ 2 ] = b [ 1 ] [ 0 ] = vp8_avg2 ( l [ 1 ], l [ 2 ] );
		b [ 0 ] [ 3 ] = b [ 1 ] [ 1 ] = vp8_avg3 ( l [ 1 ], l [ 2 ], l [ 3 ] );
		b [ 1 ] [ 2 ] = b [ 2 ] [ 0 ] = vp8_avg2 ( l [ 2 ], l [ 3 ] );
		b [ 1 ] [ 3 ] = b [ 2 ] [ 1 ] = vp8_avg3 ( l [ 2 ], l [ 3 ], l [ 3 ] );
		b [ 2 ] [ 2 ] = b [ 2 ] [ 3 ] = b [ 3 ] [ 0 ] = b [ 3 ] [ 1 ] = b [ 3 ] [ 2 ] = b [ 3 ] [ 3 ] = l [ 3 ];
	}

	for ( int32_t r = 0; r < 4; r++ )
		for ( int32_t c = 0; c < 4; c++ )
			at [ r * stride + c ] = b [ r ] [ c ];
}

void media::vp8_idct_add ( const int16_t* in, uint8_t* at, int32_t stride ) {
	const int32_t cosine = 20091;
	const int32_t sine = 35468;
	int32_t temp [ 16 ];

	for ( int32_t i = 0; i < 4; i++ ) {
		int32_t a1 = in [ i ] + in [ 8 + i ];
		int32_t b1 = in [ i ] - in [ 8 + i ];
		int32_t c1 = ( ( in [ 4 + i ] * sine ) >> 16 ) - ( in [ 12 + i ] + ( ( in [ 12 + i ] * cosine ) >> 16 ) );
		int32_t d1 = ( in [ 4 + i ] + ( ( in [ 4 + i ] * cosine ) >> 16 ) ) + ( ( in [ 12 + i ] * sine ) >> 16 );

		temp [ i ] = a1 + d1;
		temp [ 12 + i ] = a1 - d1;
		temp [ 4 + i ] = b1 + c1;
		temp [ 8 + i ] = b1 - c1;
	}

	for ( int32_t r = 0; r < 4; r++ ) {
		const int32_t* row = temp + r * 4;
		int32_t a1 = row [ 0 ] + row [ 2 ];
		int32_t b1 = row [ 0 ] - row [ 2 ];
		int32_t c1 = ( ( row [ 1 ] * sine ) >> 16 ) - ( row [ 3 ] + ( ( row [ 3 ] * cosine ) >> 16 ) );
		int32_t d1 = ( row [ 1 ] + ( ( row [ 1 ] * cosine ) >> 16 ) ) + ( ( row [ 3 ] * sine ) >> 16 );
		uint8_t* line = at + r * stride;

		line [ 0 ] = vp8_clip ( line [ 0 ] + ( ( a1 + d1 + 4 ) >> 3 ) );
		line [ 3 ] = vp8_clip ( line [ 3 ] + ( ( a1 - d1 + 4 ) >> 3 ) );
		line [ 1 ] = vp8_clip ( line [ 1 ] + ( ( b1 + c1 + 4 ) >> 3 ) );
		line [ 2 ] = vp8_clip ( line [ 2 ] + ( ( b1 - c1 + 4 ) >> 3 ) );
	}
}

void media::vp8_walsh ( const int16_t* in, int16_t* out ) {
	int32_t temp [ 16 ];

	for ( int32_t i = 0; i < 4; i++ ) {
		int32_t a1 = in [ i ] + in [ 12 + i ];
		int32_t b1 = in [ 4 + i ] + in [ 8 + i ];
		int32_t c1 = in [ 4 + i ] - in [ 8 + i ];
		int32_t d1 = in [ i ] - in [ 12 + i ];

		temp [ i ] = a1 + b1;
		temp [ 4 + i ] = c1 + d1;
		temp [ 8 + i ] = a1 - b1;
		temp [ 12 + i ] = d1 - c1;
	}

	for ( int32_t r = 0; r < 4; r++ ) {
		const int32_t* row = temp + r * 4;
		int32_t a1 = row [ 0 ] + row [ 3 ];
		int32_t b1 = row [ 1 ] + row [ 2 ];
		int32_t c1 = row [ 1 ] - row [ 2 ];
		int32_t d1 = row [ 0 ] - row [ 3 ];

		out [ r * 4 ] = static_cast < int16_t > ( ( a1 + b1 + 3 ) >> 3 );
		out [ r * 4 + 1 ] = static_cast < int16_t > ( ( c1 + d1 + 3 ) >> 3 );
		out [ r * 4 + 2 ] = static_cast < int16_t > ( ( a1 - b1 + 3 ) >> 3 );
		out [ r * 4 + 3 ] = static_cast < int16_t > ( ( d1 - c1 + 3 ) >> 3 );
	}
}