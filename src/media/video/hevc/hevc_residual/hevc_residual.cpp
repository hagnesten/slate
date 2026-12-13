#include "media/video/hevc/hevc_residual/hevc_residual.h"
#include "media/video/hevc/hevc_cabac/hevc_cabac.h"
#include "media/video/hevc/hevc_tables/hevc_tables.h"
#include "base/math/math.h"

int32_t media::hevc_scan_index ( const hevc_decoder& decoder, const hevc_unit& unit, const hevc_block& block ) {
	if ( !unit.intra )
		return 0;

	if ( !( block.log2 == 2 || ( block.log2 == 3 && ( block.component == 0 || decoder.sps->chroma_array == 3 ) ) ) )
		return 0;

	if ( block.mode >= 6 && block.mode <= 14 )
		return 2;

	if ( block.mode >= 22 && block.mode <= 30 )
		return 1;

	return 0;
}

int32_t media::hevc_significant_context ( const hevc_block& block, int32_t scan, int32_t xc, int32_t yc, int32_t xs, int32_t ys, int32_t previous, bool skip_context ) {
	int32_t c = block.component;

	if ( skip_context )
		return c == 0 ? 42 : 43;

	int32_t context = 0;

	if ( block.log2 == 2 ) {
		context = hevc_ctx_map [ ( yc << 2 ) + xc ];
	} else if ( xc + yc == 0 ) {
		context = 0;
	} else {
		int32_t xp = xc & 3;
		int32_t yp = yc & 3;

		if ( previous == 0 )
			context = xp + yp == 0 ? 2 : xp + yp < 3 ? 1 : 0;
		else if ( previous == 1 )
			context = yp == 0 ? 2 : yp == 1 ? 1 : 0;
		else if ( previous == 2 )
			context = xp == 0 ? 2 : xp == 1 ? 1 : 0;
		else
			context = 2;

		if ( c == 0 ) {
			if ( xs != 0 || ys != 0 )
				context += 3;

			if ( block.log2 == 3 )
				context += scan == 0 ? 9 : 15;
			else
				context += 21;
		} else {
			context += block.log2 == 3 ? 9 : 12;
		}
	}

	return c == 0 ? context : 27 + context;
}

int32_t media::hevc_remaining ( hevc_decoder& decoder, int32_t rice ) {
	int32_t prefix = 0;

	while ( prefix < 32 && hevc_bypass_bin ( decoder ) )
		prefix++;

	if ( prefix < 3 )
		return ( prefix << rice ) + static_cast < int32_t > ( hevc_bypass_bits ( decoder, rice ) );

	int32_t extra = prefix - 3;

	if ( prefix == 32 || extra + rice > 22 ) {
		decoder.corrupt = true;

		return 0;
	}

	return ( ( ( 1 << extra ) + 3 - 1 ) << rice ) + static_cast < int32_t > ( hevc_bypass_bits ( decoder, extra + rice ) );
}

bool media::hevc_residual_coding ( hevc_decoder& decoder, const hevc_unit& unit, hevc_block& block ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_pps& pps = *decoder.pps;
	int32_t c = block.component;
	int32_t size = 1 << block.log2;
	int32_t* levels = decoder.coefficients;

	for ( int32_t i = 0; i < size * size; i++ )
		levels [ i ] = 0;

	block.transform_skip = false;
	block.explicit_rdpcm = false;
	block.rdpcm_dir = 0;

	if ( pps.transform_skip && !unit.bypass && block.log2 <= pps.log2_max_skip )
		block.transform_skip = hevc_bin ( decoder, hevc_transform_skip + ( c ? 1 : 0 ) ) != 0;

	if ( !unit.intra && sps.explicit_rdpcm && ( block.transform_skip || unit.bypass ) ) {
		block.explicit_rdpcm = hevc_bin ( decoder, hevc_rdpcm_flag + ( c ? 1 : 0 ) ) != 0;

		if ( block.explicit_rdpcm )
			block.rdpcm_dir = static_cast < int32_t > ( hevc_bin ( decoder, hevc_rdpcm_dir + ( c ? 1 : 0 ) ) );
	}

	int32_t top = ( block.log2 << 1 ) - 1;
	int32_t offset = c == 0 ? 3 * ( block.log2 - 2 ) + ( ( block.log2 - 1 ) >> 2 ) : 15;
	int32_t shift = c == 0 ? ( block.log2 + 1 ) >> 2 : block.log2 - 2;
	int32_t prefix_x = 0;
	int32_t prefix_y = 0;

	while ( prefix_x < top && hevc_bin ( decoder, hevc_last_x + offset + ( prefix_x >> shift ) ) )
		prefix_x++;

	while ( prefix_y < top && hevc_bin ( decoder, hevc_last_y + offset + ( prefix_y >> shift ) ) )
		prefix_y++;

	int32_t last_x = prefix_x;
	int32_t last_y = prefix_y;

	if ( prefix_x > 3 ) {
		int32_t length = ( prefix_x >> 1 ) - 1;

		last_x = ( 1 << length ) * ( 2 + ( prefix_x & 1 ) ) + static_cast < int32_t > ( hevc_bypass_bits ( decoder, length ) );
	}

	if ( prefix_y > 3 ) {
		int32_t length = ( prefix_y >> 1 ) - 1;

		last_y = ( 1 << length ) * ( 2 + ( prefix_y & 1 ) ) + static_cast < int32_t > ( hevc_bypass_bits ( decoder, length ) );
	}

	int32_t scan = hevc_scan_index ( decoder, unit, block );

	if ( scan == 2 ) {
		int32_t swap = last_x;

		last_x = last_y;
		last_y = swap;
	}

	if ( last_x >= size || last_y >= size ) {
		decoder.corrupt = true;

		return false;
	}

	int32_t sub_log2 = block.log2 - 2;
	int32_t sub_side = 1 << sub_log2;
	int32_t sub_count = sub_side * sub_side;
	int32_t last_sub = 0;
	int32_t last_pos = 0;

	for ( int32_t i = 0; i < sub_count; i++ )
		if ( hevc_scans [ sub_log2 ] [ scan ] [ i ] [ 0 ] == ( last_x >> 2 ) && hevc_scans [ sub_log2 ] [ scan ] [ i ] [ 1 ] == ( last_y >> 2 ) )
			last_sub = i;

	for ( int32_t n = 0; n < 16; n++ )
		if ( hevc_scans [ 2 ] [ scan ] [ n ] [ 0 ] == ( last_x & 3 ) && hevc_scans [ 2 ] [ scan ] [ n ] [ 1 ] == ( last_y & 3 ) )
			last_pos = n;

	uint8_t coded [ 8 ] [ 8 ] = { };
	int32_t greater1_ctx = 1;
	bool lossless_like = unit.bypass || ( unit.intra && sps.implicit_rdpcm && block.transform_skip && ( block.mode == 10 || block.mode == 26 ) ) || block.explicit_rdpcm;
	bool skip_context = sps.skip_context && ( block.transform_skip || unit.bypass );
	int32_t sb_type = ( c == 0 ? 2 : 0 ) + ( block.transform_skip || unit.bypass ? 1 : 0 );

	for ( int32_t i = last_sub; i >= 0; i-- ) {
		int32_t xs = hevc_scans [ sub_log2 ] [ scan ] [ i ] [ 0 ];
		int32_t ys = hevc_scans [ sub_log2 ] [ scan ] [ i ] [ 1 ];
		int32_t right = xs + 1 < sub_side ? coded [ ys ] [ xs + 1 ] : 0;
		int32_t below = ys + 1 < sub_side ? coded [ ys + 1 ] [ xs ] : 0;
		bool infer_dc = false;

		if ( i < last_sub && i > 0 ) {
			int32_t increment = base::least ( right + below, 1 ) + ( c ? 2 : 0 );

			coded [ ys ] [ xs ] = static_cast < uint8_t > ( hevc_bin ( decoder, hevc_group_flag + increment ) );
			infer_dc = true;
		} else {
			coded [ ys ] [ xs ] = 1;
		}

		int32_t sig [ 16 ] = { };
		int32_t count = 0;
		int32_t start = 15;

		if ( i == last_sub ) {
			start = last_pos - 1;
			sig [ count++ ] = last_pos;
		}

		if ( coded [ ys ] [ xs ] ) {
			int32_t previous = right | ( below << 1 );

			for ( int32_t n = start; n >= 0; n-- ) {
				int32_t xc = ( xs << 2 ) + hevc_scans [ 2 ] [ scan ] [ n ] [ 0 ];
				int32_t yc = ( ys << 2 ) + hevc_scans [ 2 ] [ scan ] [ n ] [ 1 ];

				if ( n > 0 || !infer_dc ) {
					int32_t context = hevc_significant_context ( block, scan, xc, yc, xs, ys, previous, skip_context );

					if ( hevc_bin ( decoder, hevc_significant + context ) ) {
						sig [ count++ ] = n;
						infer_dc = false;
					}
				} else {
					sig [ count++ ] = 0;
				}
			}
		}

		if ( count == 0 )
			continue;

		int32_t ctx_set = i == 0 || c > 0 ? 0 : 2;

		if ( i != last_sub && greater1_ctx == 0 )
			ctx_set++;

		greater1_ctx = 1;

		int32_t greater [ 16 ] = { };
		int32_t first_greater = -1;
		bool escape = count > 8;

		for ( int32_t m = 0; m < base::least ( count, 8 ); m++ ) {
			greater [ m ] = static_cast < int32_t > ( hevc_bin ( decoder, hevc_greater1 + ctx_set * 4 + greater1_ctx + ( c ? 16 : 0 ) ) );

			if ( greater [ m ] ) {
				greater1_ctx = 0;

				if ( first_greater < 0 )
					first_greater = m;
				else
					escape = true;
			} else if ( greater1_ctx > 0 && greater1_ctx < 3 ) {
				greater1_ctx++;
			}
		}

		bool hidden = pps.sign_hiding && !lossless_like && sig [ 0 ] - sig [ count - 1 ] > 3;

		if ( first_greater >= 0 ) {
			int32_t second = static_cast < int32_t > ( hevc_bin ( decoder, hevc_greater2 + ctx_set + ( c ? 4 : 0 ) ) );

			greater [ first_greater ] += second;

			if ( second )
				escape = true;
		}

		if ( sps.bypass_align && escape )
			decoder.cabac.range = 256;

		int32_t sign_count = hidden ? count - 1 : count;
		uint8_t signs [ 16 ] = { };

		for ( int32_t m = 0; m < sign_count; m++ )
			signs [ m ] = static_cast < uint8_t > ( hevc_bypass_bin ( decoder ) );

		int32_t rice = sps.persistent_rice ? decoder.stats [ sb_type ] / 4 : 0;
		bool rice_set = false;
		int32_t sum = 0;

		for ( int32_t m = 0; m < count; m++ ) {
			int32_t n = sig [ m ];
			int32_t xc = ( xs << 2 ) + hevc_scans [ 2 ] [ scan ] [ n ] [ 0 ];
			int32_t yc = ( ys << 2 ) + hevc_scans [ 2 ] [ scan ] [ n ] [ 1 ];
			int32_t base_level = m < 8 ? 1 + greater [ m ] : 1;
			int32_t level = base_level;

			if ( base_level == ( m < 8 ? ( m == first_greater ? 3 : 2 ) : 1 ) ) {
				int32_t remaining = hevc_remaining ( decoder, rice );

				level = base_level + remaining;

				if ( level > 3 * ( 1 << rice ) )
					rice = sps.persistent_rice ? rice + 1 : base::least ( rice + 1, 4 );

				if ( sps.persistent_rice && !rice_set ) {
					int32_t initial = decoder.stats [ sb_type ] / 4;

					if ( remaining >= ( 3 << initial ) )
						decoder.stats [ sb_type ]++;
					else if ( 2 * remaining < ( 1 << initial ) && decoder.stats [ sb_type ] > 0 )
						decoder.stats [ sb_type ]--;

					rice_set = true;
				}
			}

			if ( hidden ) {
				sum += level;

				if ( m == count - 1 && ( sum & 1 ) )
					level = -level;
			}

			if ( m < sign_count && signs [ m ] )
				level = -level;

			levels [ yc * size + xc ] = level;
		}
	}

	return !decoder.corrupt;
}