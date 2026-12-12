#include "media/video/avc/avc_switching/avc_switching.h"
#include "media/video/avc/avc_constants/avc_constants.h"
#include "media/video/avc/avc_build/avc_build.h"
#include "base/math/math.h"

void media::avc_switched_chroma ( avc_decoder& decoder, int32_t address, const int32_t* blue, const int32_t* red, bool switching ) {
	const avc_block& block = decoder.blocks [ address ];
	const int32_t* predictions [ 2 ] = { blue, red };

	for ( int32_t c = 1; c < 3; c++ ) {
		int32_t qs = avc_chroma_qp [ base::clamp ( decoder.head.qs + decoder.set->chroma_offset [ c - 1 ], 0, 51 ) ];
		int32_t samples [ 64 ];

		avc_switch_chroma ( decoder, predictions [ c - 1 ], decoder.work.dc [ c ], decoder.work.ac [ c ], block.chroma_qp [ c - 1 ], qs, switching, samples );
		avc_store_block ( decoder, address, c, 0, 0, 8, 8, samples, nullptr, decoder.sequence->chroma_depth );
	}
}

int32_t media::avc_scale_kind ( int32_t i, int32_t j ) {
	if ( i % 2 == 0 && j % 2 == 0 )
		return 0;

	return i % 2 == 1 && j % 2 == 1 ? 1 : 2;
}

int32_t media::avc_requantize ( int32_t value, int32_t qs, int32_t i, int32_t j, int32_t extra ) {
	const int32_t w [ 6 ] [ 3 ] = { { 13107, 5243, 8066 }, { 11916, 4660, 7490 }, { 10082, 4194, 6554 }, { 9362, 3647, 5825 }, { 8192, 3355, 5243 }, { 7282, 2893, 4559 } };
	int32_t magnitude = value < 0 ? -value : value;
	int32_t shift = 15 + extra + qs / 6;
	int32_t level = static_cast < int32_t > ( ( static_cast < int64_t > ( magnitude ) * w [ qs % 6 ] [ avc_scale_kind ( i, j ) ] + ( static_cast < int64_t > ( 1 ) << ( shift - 1 ) ) ) >> shift );

	return value < 0 ? -level : level;
}

int32_t media::avc_dequantize ( int32_t level, int32_t qp, int32_t i, int32_t j ) {
	const int32_t a [ 3 ] = { 16, 25, 20 };
	int32_t kind = avc_scale_kind ( i, j );

	return ( ( level * 16 * avc_norm4 [ qp % 6 ] [ kind ] * a [ kind ] ) << ( qp / 6 ) ) >> 10;
}

void media::avc_forward4 ( const int32_t* samples, int32_t* out ) {
	const int32_t t [ 4 ] [ 4 ] = { { 1, 1, 1, 1 }, { 2, 1, -1, -2 }, { 1, -1, -1, 1 }, { 1, -2, 2, -1 } };
	int32_t temp [ 16 ] = { };

	for ( int32_t i = 0; i < 4; i++ )
		for ( int32_t j = 0; j < 4; j++ )
			for ( int32_t k = 0; k < 4; k++ )
				temp [ i * 4 + j ] += t [ i ] [ k ] * samples [ k * 4 + j ];

	for ( int32_t i = 0; i < 4; i++ ) {
		for ( int32_t j = 0; j < 4; j++ ) {
			out [ i * 4 + j ] = 0;

			for ( int32_t k = 0; k < 4; k++ )
				out [ i * 4 + j ] += temp [ i * 4 + k ] * t [ j ] [ k ];
		}
	}
}

void media::avc_rebuild4 ( const int32_t* levels, int32_t qs, bool keep_dc, int32_t* samples ) {
	for ( int32_t i = 0; i < 4; i++ ) {
		for ( int32_t j = 0; j < 4; j++ ) {
			int32_t scale = 16 * avc_norm4 [ qs % 6 ] [ avc_scale_kind ( i, j ) ];
			int32_t level = levels [ i * 4 + j ];

			samples [ i * 4 + j ] = qs >= 24 ? ( level * scale ) << ( qs / 6 - 4 ) : ( level * scale + ( 1 << ( 3 - qs / 6 ) ) ) >> ( 4 - qs / 6 );
		}
	}

	if ( keep_dc )
		samples [ 0 ] = levels [ 0 ];

	avc_transform4 ( samples );
}

void media::avc_switch_luma ( const avc_decoder& decoder, const int32_t* prediction, const int32_t* levels, int32_t qp, int32_t qs, bool switching, int32_t* out ) {
	int32_t predicted [ 16 ];
	int32_t residual [ 16 ] = { };
	int32_t combined [ 16 ];

	avc_forward4 ( prediction, predicted );

	for ( int32_t k = 0; k < 16; k++ )
		residual [ avc_scan4 [ decoder.scan ] [ k ] ] = levels [ k ];

	for ( int32_t i = 0; i < 4; i++ ) {
		for ( int32_t j = 0; j < 4; j++ ) {
			int32_t at = i * 4 + j;

			if ( switching )
				combined [ at ] = residual [ at ] + avc_requantize ( predicted [ at ], qs, i, j, 0 );
			else
				combined [ at ] = avc_requantize ( predicted [ at ] + avc_dequantize ( residual [ at ], qp, i, j ), qs, i, j, 0 );
		}
	}

	avc_rebuild4 ( combined, qs, false, out );
}

void media::avc_switch_chroma ( const avc_decoder& decoder, const int32_t* prediction, const int32_t* dc_levels, const int32_t ac_levels [ 4 ] [ 16 ], int32_t qp, int32_t qs, bool switching, int32_t* out ) {
	int32_t predicted [ 4 ] [ 16 ];

	for ( int32_t blk = 0; blk < 4; blk++ ) {
		int32_t samples [ 16 ];

		for ( int32_t y = 0; y < 4; y++ )
			for ( int32_t x = 0; x < 4; x++ )
				samples [ y * 4 + x ] = prediction [ ( ( blk >> 1 ) * 4 + y ) * 8 + ( blk & 1 ) * 4 + x ];

		avc_forward4 ( samples, predicted [ blk ] );
	}

	int32_t a = predicted [ 0 ] [ 0 ];
	int32_t b = predicted [ 1 ] [ 0 ];
	int32_t c = predicted [ 2 ] [ 0 ];
	int32_t d = predicted [ 3 ] [ 0 ];
	int32_t transformed [ 4 ] = { a + b + c + d, a - b + c - d, a + b - c - d, a - b - c + d };
	int32_t quantized [ 4 ];
	int32_t dc_scale = 16 * avc_norm4 [ qp % 6 ] [ 0 ];
	int32_t back_scale = 16 * avc_norm4 [ qs % 6 ] [ 0 ];

	for ( int32_t k = 0; k < 4; k++ ) {
		int32_t level = dc_levels [ k ];

		if ( switching )
			quantized [ k ] = avc_requantize ( transformed [ k ], qs, 0, 0, 1 ) + level;
		else
			quantized [ k ] = avc_requantize ( transformed [ k ] + ( ( ( level * dc_scale * 16 ) << ( qp / 6 ) ) >> 9 ), qs, 0, 0, 1 );
	}

	int32_t f [ 4 ] = {
		quantized [ 0 ] + quantized [ 1 ] + quantized [ 2 ] + quantized [ 3 ],
		quantized [ 0 ] - quantized [ 1 ] + quantized [ 2 ] - quantized [ 3 ],
		quantized [ 0 ] + quantized [ 1 ] - quantized [ 2 ] - quantized [ 3 ],
		quantized [ 0 ] - quantized [ 1 ] - quantized [ 2 ] + quantized [ 3 ]
	};

	for ( int32_t blk = 0; blk < 4; blk++ ) {
		int32_t combined [ 16 ];
		int32_t residual [ 16 ] = { };
		int32_t samples [ 16 ];

		for ( int32_t k = 1; k < 16; k++ )
			residual [ avc_scan4 [ decoder.scan ] [ k ] ] = ac_levels [ blk ] [ k - 1 ];

		for ( int32_t i = 0; i < 4; i++ ) {
			for ( int32_t j = 0; j < 4; j++ ) {
				int32_t at = i * 4 + j;

				if ( at == 0 )
					combined [ at ] = ( ( f [ blk ] * back_scale ) << ( qs / 6 ) ) >> 5;
				else if ( switching )
					combined [ at ] = residual [ at ] + avc_requantize ( predicted [ blk ] [ at ], qs, i, j, 0 );
				else
					combined [ at ] = avc_requantize ( predicted [ blk ] [ at ] + avc_dequantize ( residual [ at ], qp, i, j ), qs, i, j, 0 );
			}
		}

		avc_rebuild4 ( combined, qs, true, samples );

		for ( int32_t y = 0; y < 4; y++ )
			for ( int32_t x = 0; x < 4; x++ )
				out [ ( ( blk >> 1 ) * 4 + y ) * 8 + ( blk & 1 ) * 4 + x ] = samples [ y * 4 + x ];
	}
}