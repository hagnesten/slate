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