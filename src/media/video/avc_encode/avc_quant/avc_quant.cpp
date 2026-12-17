#include "media/video/avc_encode/avc_quant/avc_quant.h"
#include "media/video/avc/avc_constants/avc_constants.h"

void media::avc_core4 ( const int32_t* residual, int32_t* out ) {
	int32_t temp [ 16 ];

	for ( int32_t i = 0; i < 4; i++ ) {
		const int32_t* r = residual + i * 4;
		int32_t s03 = r [ 0 ] + r [ 3 ];
		int32_t d03 = r [ 0 ] - r [ 3 ];
		int32_t s12 = r [ 1 ] + r [ 2 ];
		int32_t d12 = r [ 1 ] - r [ 2 ];

		temp [ i * 4 + 0 ] = s03 + s12;
		temp [ i * 4 + 1 ] = 2 * d03 + d12;
		temp [ i * 4 + 2 ] = s03 - s12;
		temp [ i * 4 + 3 ] = d03 - 2 * d12;
	}

	for ( int32_t j = 0; j < 4; j++ ) {
		int32_t s03 = temp [ j ] + temp [ 12 + j ];
		int32_t d03 = temp [ j ] - temp [ 12 + j ];
		int32_t s12 = temp [ 4 + j ] + temp [ 8 + j ];
		int32_t d12 = temp [ 4 + j ] - temp [ 8 + j ];

		out [ j ] = s03 + s12;
		out [ 4 + j ] = 2 * d03 + d12;
		out [ 8 + j ] = s03 - s12;
		out [ 12 + j ] = d03 - 2 * d12;
	}
}

int32_t media::avc_quant_scale ( int32_t qp, int32_t position ) {
	const int32_t factors [ 6 ] [ 3 ] = { { 13107, 5243, 8066 }, { 11916, 4660, 7490 }, { 10082, 4194, 6554 }, { 9362, 3647, 5825 }, { 8192, 3355, 5243 }, { 7282, 2893, 4559 } };
	int32_t x = position % 4;
	int32_t y = position / 4;
	int32_t kind = x % 2 == 0 && y % 2 == 0 ? 0 : x % 2 == 1 && y % 2 == 1 ? 1 : 2;

	return factors [ qp % 6 ] [ kind ];
}

int32_t media::avc_quantize ( int32_t value, int32_t scale, int32_t shift, bool intra ) {
	int32_t magnitude = value < 0 ? -value : value;
	int64_t round = ( static_cast < int64_t > ( 1 ) << shift ) / ( intra ? 3 : 6 );
	int32_t level = static_cast < int32_t > ( ( static_cast < int64_t > ( magnitude ) * scale + round ) >> shift );

	return value < 0 ? -level : level;
}

int32_t media::avc_quant4 ( const int32_t* coefficients, int32_t qp, bool intra, int32_t scan, bool skip_dc, int32_t* levels ) {
	int32_t count = 0;

	for ( int32_t k = skip_dc ? 1 : 0; k < 16; k++ ) {
		int32_t position = avc_scan4 [ scan ] [ k ];
		int32_t level = avc_quantize ( coefficients [ position ], avc_quant_scale ( qp, position ), 15 + qp / 6, intra );

		levels [ skip_dc ? k - 1 : k ] = level;
		count += level != 0 ? 1 : 0;
	}

	return count;
}

void media::avc_quiet_limits ( int32_t qp, bool intra, int32_t* limits ) {
	int32_t shift = 15 + qp / 6;
	int64_t whole = static_cast < int64_t > ( 1 ) << shift;
	int64_t round = whole / ( intra ? 3 : 6 );
	const int32_t spots [ 3 ] = { 0, 5, 1 };

	for ( int32_t kind = 0; kind < 3; kind++ )
		limits [ kind ] = static_cast < int32_t > ( ( whole - round - 1 ) / avc_quant_scale ( qp, spots [ kind ] ) );
}

bool media::avc_quiet4 ( const int32_t* coefficients, const int32_t* limits ) {
	for ( int32_t y = 0; y < 4; y++ ) {
		for ( int32_t x = 0; x < 4; x++ ) {
			int32_t value = coefficients [ y * 4 + x ];
			int32_t kind = x % 2 == 0 && y % 2 == 0 ? 0 : x % 2 == 1 && y % 2 == 1 ? 1 : 2;

			if ( ( value < 0 ? -value : value ) > limits [ kind ] )
				return false;
		}
	}

	return true;
}

void media::avc_quant_luma_dc ( const int32_t* dc, int32_t qp, int32_t scan, int32_t* levels ) {
	int32_t temp [ 16 ];
	int32_t out [ 16 ];

	for ( int32_t i = 0; i < 4; i++ ) {
		const int32_t* r = dc + i * 4;
		int32_t s01 = r [ 0 ] + r [ 1 ];
		int32_t d01 = r [ 0 ] - r [ 1 ];
		int32_t s23 = r [ 2 ] + r [ 3 ];
		int32_t d23 = r [ 2 ] - r [ 3 ];

		temp [ i * 4 + 0 ] = s01 + s23;
		temp [ i * 4 + 1 ] = s01 - s23;
		temp [ i * 4 + 2 ] = d01 - d23;
		temp [ i * 4 + 3 ] = d01 + d23;
	}

	for ( int32_t j = 0; j < 4; j++ ) {
		int32_t s01 = temp [ j ] + temp [ 4 + j ];
		int32_t d01 = temp [ j ] - temp [ 4 + j ];
		int32_t s23 = temp [ 8 + j ] + temp [ 12 + j ];
		int32_t d23 = temp [ 8 + j ] - temp [ 12 + j ];

		out [ j ] = ( s01 + s23 ) >> 1;
		out [ 4 + j ] = ( s01 - s23 ) >> 1;
		out [ 8 + j ] = ( d01 - d23 ) >> 1;
		out [ 12 + j ] = ( d01 + d23 ) >> 1;
	}

	for ( int32_t k = 0; k < 16; k++ ) {
		int32_t position = avc_scan4 [ scan ] [ k ];

		levels [ k ] = avc_quantize ( out [ position ], avc_quant_scale ( qp, 0 ), 16 + qp / 6, true );
	}
}

void media::avc_quant_chroma_dc ( const int32_t* dc, int32_t qp, bool intra, int32_t* levels ) {
	int32_t f [ 4 ] = { dc [ 0 ] + dc [ 1 ] + dc [ 2 ] + dc [ 3 ], dc [ 0 ] - dc [ 1 ] + dc [ 2 ] - dc [ 3 ], dc [ 0 ] + dc [ 1 ] - dc [ 2 ] - dc [ 3 ], dc [ 0 ] - dc [ 1 ] - dc [ 2 ] + dc [ 3 ] };

	for ( int32_t k = 0; k < 4; k++ )
		levels [ k ] = avc_quantize ( f [ k ], avc_quant_scale ( qp, 0 ), 16 + qp / 6, intra );
}

int32_t media::avc_satd4 ( const int32_t* difference ) {
	int32_t temp [ 16 ];
	int32_t sum = 0;

	for ( int32_t i = 0; i < 4; i++ ) {
		const int32_t* r = difference + i * 4;
		int32_t s01 = r [ 0 ] + r [ 1 ];
		int32_t d01 = r [ 0 ] - r [ 1 ];
		int32_t s23 = r [ 2 ] + r [ 3 ];
		int32_t d23 = r [ 2 ] - r [ 3 ];

		temp [ i * 4 + 0 ] = s01 + s23;
		temp [ i * 4 + 1 ] = s01 - s23;
		temp [ i * 4 + 2 ] = d01 - d23;
		temp [ i * 4 + 3 ] = d01 + d23;
	}

	for ( int32_t j = 0; j < 4; j++ ) {
		int32_t s01 = temp [ j ] + temp [ 4 + j ];
		int32_t d01 = temp [ j ] - temp [ 4 + j ];
		int32_t s23 = temp [ 8 + j ] + temp [ 12 + j ];
		int32_t d23 = temp [ 8 + j ] - temp [ 12 + j ];
		int32_t values [ 4 ] = { s01 + s23, s01 - s23, d01 - d23, d01 + d23 };

		for ( int32_t value : values )
			sum += value < 0 ? -value : value;
	}

	return sum >> 1;
}

void media::avc_core8_line ( const int32_t* in, int32_t step, int32_t* out, int32_t out_step ) {
	int32_t a0 = in [ 0 ] + in [ 7 * step ];
	int32_t a1 = in [ step ] + in [ 6 * step ];
	int32_t a2 = in [ 2 * step ] + in [ 5 * step ];
	int32_t a3 = in [ 3 * step ] + in [ 4 * step ];
	int32_t a4 = in [ 0 ] - in [ 7 * step ];
	int32_t a5 = in [ step ] - in [ 6 * step ];
	int32_t a6 = in [ 2 * step ] - in [ 5 * step ];
	int32_t a7 = in [ 3 * step ] - in [ 4 * step ];
	int32_t b0 = a0 + a3;
	int32_t b1 = a1 + a2;
	int32_t b2 = a0 - a3;
	int32_t b3 = a1 - a2;
	int32_t b4 = a5 + a6 + ( ( a4 >> 1 ) + a4 );
	int32_t b5 = a4 - a7 - ( ( a6 >> 1 ) + a6 );
	int32_t b6 = a4 + a7 - ( ( a5 >> 1 ) + a5 );
	int32_t b7 = a5 - a6 + ( ( a7 >> 1 ) + a7 );

	out [ 0 ] = b0 + b1;
	out [ 4 * out_step ] = b0 - b1;
	out [ 2 * out_step ] = b2 + ( b3 >> 1 );
	out [ 6 * out_step ] = ( b2 >> 1 ) - b3;
	out [ out_step ] = b4 + ( b7 >> 2 );
	out [ 3 * out_step ] = b5 + ( b6 >> 2 );
	out [ 5 * out_step ] = b6 - ( b5 >> 2 );
	out [ 7 * out_step ] = ( b4 >> 2 ) - b7;
}

void media::avc_core8 ( const int32_t* residual, int32_t* out ) {
	int32_t temp [ 64 ];

	for ( int32_t i = 0; i < 8; i++ )
		avc_core8_line ( residual + i * 8, 1, temp + i * 8, 1 );

	for ( int32_t j = 0; j < 8; j++ )
		avc_core8_line ( temp + j, 8, out + j, 8 );
}

int32_t media::avc_quant8_scale ( int32_t qp, int32_t position ) {
	const int32_t factors [ 6 ] [ 6 ] = { { 13107, 11428, 20972, 12222, 16777, 15481 }, { 11916, 10826, 19174, 11058, 14980, 14290 }, { 10082, 8943, 15978, 9675, 12710, 11985 }, { 9362, 8228, 14913, 8931, 11984, 11259 }, { 8192, 7346, 13159, 7740, 10486, 9777 }, { 7282, 6428, 11570, 6830, 9118, 8640 } };
	int32_t i = position / 8;
	int32_t j = position % 8;
	int32_t kind = 5;

	if ( i % 4 == 0 && j % 4 == 0 )
		kind = 0;
	else if ( i % 2 == 1 && j % 2 == 1 )
		kind = 1;
	else if ( i % 4 == 2 && j % 4 == 2 )
		kind = 2;
	else if ( ( i % 4 == 0 && j % 2 == 1 ) || ( i % 2 == 1 && j % 4 == 0 ) )
		kind = 3;
	else if ( ( i % 4 == 0 && j % 4 == 2 ) || ( i % 4 == 2 && j % 4 == 0 ) )
		kind = 4;

	return factors [ qp % 6 ] [ kind ];
}

int32_t media::avc_quant8 ( const int32_t* coefficients, int32_t qp, bool intra, int32_t* levels ) {
	int32_t count = 0;

	for ( int32_t k = 0; k < 64; k++ ) {
		int32_t position = avc_scan8 [ 0 ] [ k ];
		int32_t level = avc_quantize ( coefficients [ position ], avc_quant8_scale ( qp, position ), 16 + qp / 6, intra );

		levels [ k ] = level;
		count += level != 0 ? 1 : 0;
	}

	return count;
}

int32_t media::avc_sa8d ( const int32_t* difference ) {
	int32_t temp [ 64 ];
	int32_t sum = 0;

	for ( int32_t i = 0; i < 8; i++ ) {
		int32_t row [ 8 ];

		for ( int32_t k = 0; k < 8; k++ )
			row [ k ] = difference [ i * 8 + k ];

		for ( int32_t span = 1; span < 8; span <<= 1 ) {
			for ( int32_t k = 0; k < 8; k += 2 * span ) {
				for ( int32_t m = k; m < k + span; m++ ) {
					int32_t a = row [ m ];
					int32_t b = row [ m + span ];

					row [ m ] = a + b;
					row [ m + span ] = a - b;
				}
			}
		}

		for ( int32_t k = 0; k < 8; k++ )
			temp [ i * 8 + k ] = row [ k ];
	}

	for ( int32_t j = 0; j < 8; j++ ) {
		int32_t column [ 8 ];

		for ( int32_t k = 0; k < 8; k++ )
			column [ k ] = temp [ k * 8 + j ];

		for ( int32_t span = 1; span < 8; span <<= 1 ) {
			for ( int32_t k = 0; k < 8; k += 2 * span ) {
				for ( int32_t m = k; m < k + span; m++ ) {
					int32_t a = column [ m ];
					int32_t b = column [ m + span ];

					column [ m ] = a + b;
					column [ m + span ] = a - b;
				}
			}
		}

		for ( int32_t k = 0; k < 8; k++ )
			sum += column [ k ] < 0 ? -column [ k ] : column [ k ];
	}

	return ( sum + 2 ) >> 2;
}

int32_t media::avc_satd ( const int32_t* source, const int32_t* prediction, int32_t width, int32_t height ) {
	int32_t total = 0;

	for ( int32_t by = 0; by < height; by += 4 ) {
		for ( int32_t bx = 0; bx < width; bx += 4 ) {
			int32_t difference [ 16 ];

			for ( int32_t y = 0; y < 4; y++ )
				for ( int32_t x = 0; x < 4; x++ )
					difference [ y * 4 + x ] = source [ ( by + y ) * width + bx + x ] - prediction [ ( by + y ) * width + bx + x ];

			total += avc_satd4 ( difference );
		}
	}

	return total;
}