#include "media/video/hevc/hevc_cabac/hevc_cabac.h"
#include "media/video/hevc/hevc_tables/hevc_tables.h"
#include "media/video/avc/avc_cabac/avc_cabac.h"
#include "base/math/math.h"

void media::hevc_init_contexts ( hevc_decoder& decoder ) {
	const hevc_slice& slice = decoder.slice;
	int32_t kind = slice.type == hevc_slice_i ? 0 : slice.type == hevc_slice_p ? ( slice.cabac_init ? 2 : 1 ) : ( slice.cabac_init ? 1 : 2 );
	int32_t qp = base::clamp ( slice.qp, 0, 51 );

	for ( int32_t i = 0; i < hevc_contexts; i++ ) {
		int32_t value = hevc_init_values [ kind ] [ i ];
		int32_t m = ( value >> 4 ) * 5 - 45;
		int32_t n = ( ( value & 15 ) << 3 ) - 16;
		int32_t state = base::clamp ( ( ( m * qp ) >> 4 ) + n, 1, 126 );

		decoder.cabac.states [ i ] = static_cast < uint8_t > ( state <= 63 ? ( 63 - state ) << 1 : ( ( state - 64 ) << 1 ) | 1 );
	}

	for ( int32_t i = 0; i < 4; i++ )
		decoder.stats [ i ] = 0;
}

uint32_t media::hevc_bin ( hevc_decoder& decoder, int32_t context ) {
	return avc_decision ( decoder.cabac, context );
}

uint32_t media::hevc_bypass_bin ( hevc_decoder& decoder ) {
	return avc_bypass ( decoder.cabac );
}

uint32_t media::hevc_bypass_bits ( hevc_decoder& decoder, int32_t count ) {
	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ )
		value = value << 1 | avc_bypass ( decoder.cabac );

	return value;
}

int32_t media::hevc_exp_golomb ( hevc_decoder& decoder, int32_t k ) {
	int32_t value = 0;

	while ( k < 31 && avc_bypass ( decoder.cabac ) ) {
		value += 1 << k;
		k++;
	}

	if ( k >= 31 ) {
		decoder.corrupt = true;

		return 0;
	}

	return value + static_cast < int32_t > ( hevc_bypass_bits ( decoder, k ) );
}

int32_t media::hevc_read_part_mode ( hevc_decoder& decoder, bool intra, int32_t log2, bool amp ) {
	const hevc_sps& sps = *decoder.sps;

	if ( hevc_bin ( decoder, hevc_part_mode ) )
		return 0;

	if ( intra )
		return 3;

	if ( log2 == sps.log2_min_cb ) {
		if ( log2 == 3 )
			return hevc_bin ( decoder, hevc_part_mode + 1 ) ? 1 : 2;

		if ( hevc_bin ( decoder, hevc_part_mode + 1 ) )
			return 1;

		return hevc_bin ( decoder, hevc_part_mode + 2 ) ? 2 : 3;
	}

	if ( !amp )
		return hevc_bin ( decoder, hevc_part_mode + 1 ) ? 1 : 2;

	if ( hevc_bin ( decoder, hevc_part_mode + 1 ) ) {
		if ( hevc_bin ( decoder, hevc_part_mode + 3 ) )
			return 1;

		return hevc_bypass_bin ( decoder ) ? 5 : 4;
	}

	if ( hevc_bin ( decoder, hevc_part_mode + 3 ) )
		return 2;

	return hevc_bypass_bin ( decoder ) ? 7 : 6;
}

int32_t media::hevc_read_merge_index ( hevc_decoder& decoder ) {
	int32_t top = decoder.slice.max_merge - 1;

	if ( top == 0 )
		return 0;

	int32_t index = static_cast < int32_t > ( hevc_bin ( decoder, hevc_merge_index ) );

	if ( index == 0 )
		return 0;

	while ( index < top && hevc_bypass_bin ( decoder ) )
		index++;

	return index;
}

int32_t media::hevc_read_inter_dir ( hevc_decoder& decoder, int32_t width, int32_t height, int32_t depth ) {
	if ( width + height == 12 )
		return static_cast < int32_t > ( hevc_bin ( decoder, hevc_inter_dir + 4 ) );

	if ( hevc_bin ( decoder, hevc_inter_dir + depth ) )
		return 2;

	return static_cast < int32_t > ( hevc_bin ( decoder, hevc_inter_dir + 4 ) );
}

int32_t media::hevc_read_ref_index ( hevc_decoder& decoder, int32_t count ) {
	int32_t top = count - 1;
	int32_t index = 0;

	while ( index < top && index < 2 && hevc_bin ( decoder, hevc_ref_index + index ) )
		index++;

	if ( index == 2 )
		while ( index < top && hevc_bypass_bin ( decoder ) )
			index++;

	return index;
}

void media::hevc_read_mvd ( hevc_decoder& decoder, int32_t* mvd ) {
	int32_t greater0 [ 2 ] = { };
	int32_t greater1 [ 2 ] = { };

	greater0 [ 0 ] = static_cast < int32_t > ( hevc_bin ( decoder, hevc_mvd_greater0 ) );
	greater0 [ 1 ] = static_cast < int32_t > ( hevc_bin ( decoder, hevc_mvd_greater0 ) );

	for ( int32_t i = 0; i < 2; i++ )
		if ( greater0 [ i ] )
			greater1 [ i ] = static_cast < int32_t > ( hevc_bin ( decoder, hevc_mvd_greater1 ) );

	for ( int32_t i = 0; i < 2; i++ ) {
		mvd [ i ] = 0;

		if ( !greater0 [ i ] )
			continue;

		int32_t magnitude = 1;

		if ( greater1 [ i ] )
			magnitude = hevc_exp_golomb ( decoder, 1 ) + 2;

		mvd [ i ] = hevc_bypass_bin ( decoder ) ? -magnitude : magnitude;
	}
}

int32_t media::hevc_read_qp_delta ( hevc_decoder& decoder ) {
	int32_t prefix = 0;

	while ( prefix < 5 && hevc_bin ( decoder, hevc_qp_delta + ( prefix == 0 ? 0 : 1 ) ) )
		prefix++;

	int32_t magnitude = prefix;

	if ( prefix >= 5 )
		magnitude += hevc_exp_golomb ( decoder, 0 );

	if ( magnitude == 0 )
		return 0;

	return hevc_bypass_bin ( decoder ) ? -magnitude : magnitude;
}

int32_t media::hevc_read_chroma_mode ( hevc_decoder& decoder ) {
	if ( !hevc_bin ( decoder, hevc_chroma_mode ) )
		return 4;

	return static_cast < int32_t > ( hevc_bypass_bits ( decoder, 2 ) );
}