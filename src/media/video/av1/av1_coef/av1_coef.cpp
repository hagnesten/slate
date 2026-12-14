#include "media/video/av1/av1_coef/av1_coef.h"
#include "media/video/av1/av1_modes/av1_modes.h"
#include "media/video/av1/av1_obu/av1_obu.h"
#include "media/video/av1/av1_lookup/av1_lookup.h"
#include "media/video/av1/av1_tables/av1_tables.h"
#include "base/math/math.h"

int32_t media::av1_tx_set ( int32_t size, bool inter, bool reduced ) {
	int32_t group = 0;

	if ( size == 2 )
		group = 1;
	else if ( size == 3 || size == 9 || size == 10 || size == 15 || size == 16 )
		group = 2;
	else if ( size == 4 || size == 11 || size == 12 || size == 17 || size == 18 )
		group = 3;

	if ( group == 3 )
		return 0;

	if ( !reduced ) {
		if ( !inter )
			return group == 0 ? 3 : group == 1 ? 2 : 0;

		return group == 0 ? 5 : group == 1 ? 4 : 1;
	}

	if ( !inter )
		return group <= 1 ? 2 : 0;

	return 1;
}

const int16_t* media::av1_scan ( int32_t size, int32_t type ) {
	int32_t kind = type == 10 || type == 12 || type == 14 ? 1 : type == 11 || type == 13 || type == 15 ? 2 : 0;
	const int16_t* defaults [ 19 ] = { av1_default_scan_4x4, av1_default_scan_8x8, av1_default_scan_16x16, av1_default_scan_32x32, av1_default_scan_32x32, av1_default_scan_4x8, av1_default_scan_8x4, av1_default_scan_8x16, av1_default_scan_16x8, av1_default_scan_16x32, av1_default_scan_32x16, av1_default_scan_32x32, av1_default_scan_32x32, av1_default_scan_4x16, av1_default_scan_16x4, av1_default_scan_8x32, av1_default_scan_32x8, av1_default_scan_16x32, av1_default_scan_32x16 };
	const int16_t* rows [ 19 ] = { av1_mrow_scan_4x4, av1_mrow_scan_8x8, av1_mrow_scan_16x16, av1_mrow_scan_32x32, av1_mrow_scan_32x32, av1_mrow_scan_4x8, av1_mrow_scan_8x4, av1_mrow_scan_8x16, av1_mrow_scan_16x8, av1_mrow_scan_16x32, av1_mrow_scan_32x16, av1_mrow_scan_32x32, av1_mrow_scan_32x32, av1_mrow_scan_4x16, av1_mrow_scan_16x4, av1_mrow_scan_8x32, av1_mrow_scan_32x8, av1_mrow_scan_16x32, av1_mrow_scan_32x16 };
	const int16_t* cols [ 19 ] = { av1_mcol_scan_4x4, av1_mcol_scan_8x8, av1_mcol_scan_16x16, av1_mcol_scan_32x32, av1_mcol_scan_32x32, av1_mcol_scan_4x8, av1_mcol_scan_8x4, av1_mcol_scan_8x16, av1_mcol_scan_16x8, av1_mcol_scan_16x32, av1_mcol_scan_32x16, av1_mcol_scan_32x32, av1_mcol_scan_32x32, av1_mcol_scan_4x16, av1_mcol_scan_16x4, av1_mcol_scan_8x32, av1_mcol_scan_32x8, av1_mcol_scan_16x32, av1_mcol_scan_32x16 };

	return kind == 1 ? rows [ size ] : kind == 2 ? cols [ size ] : defaults [ size ];
}

int32_t media::av1_adjusted_tx ( int32_t size ) {
	if ( size == 4 || size == 11 || size == 12 )
		return 3;

	if ( size == 17 )
		return 9;

	if ( size == 18 )
		return 10;

	return size;
}

int32_t media::av1_qm_offset ( int32_t size ) {
	int32_t offset = 0;

	for ( int32_t t = 0; t < size; t++ )
		if ( av1_adjusted_tx ( t ) == t )
			offset += av1_tx_wide [ t ] * av1_tx_high [ t ];

	return offset;
}

int32_t media::av1_compute_tx_type ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t size, int32_t block_x, int32_t block_y ) {
	const av1_block& b = lane.block;
	const av1_header& header = decoder.header;

	if ( b.lossless || av1_tx_size_sqr_up [ size ] > 3 )
		return 0;

	int32_t set = av1_tx_set ( size, b.is_inter, header.reduced_tx );

	if ( plane == 0 )
		return decoder.tx_types [ block_y * header.mi_cols + block_x ];

	if ( b.is_inter ) {
		int32_t x4 = base::most ( b.col, block_x << decoder.sequence.sub_x );
		int32_t y4 = base::most ( b.row, block_y << decoder.sequence.sub_y );
		int32_t type = decoder.tx_types [ y4 * header.mi_cols + x4 ];

		if ( !( av1_tx_used [ av1_tx_set ( size, true, header.reduced_tx ) ] & ( 1 << type ) ) )
			return 0;

		return type;
	}

	int32_t mode = b.uv_mode == av1_cfl_pred ? av1_dc_pred : b.uv_mode;
	int32_t type = av1_intra_tx_type [ mode ];

	if ( !( av1_tx_used [ set ] & ( 1 << type ) ) )
		return 0;

	return type;
}

void media::av1_read_tx_type ( av1_decoder& decoder, av1_lane& lane, int32_t size, int32_t block_x, int32_t block_y ) {
	const av1_block& b = lane.block;
	const av1_header& header = decoder.header;
	int32_t type = 0;
	int32_t set = av1_tx_set ( size, b.is_inter, header.reduced_tx );
	int32_t q = header.segments.enabled ? av1_qindex ( decoder, true, b.segment, 0 ) : header.base_q;

	if ( !b.lossless && av1_tx_size_sqr_up [ size ] <= 3 && av1_tx_set_count [ set ] > 1 && q > 0 && !b.skip && !av1_feature ( decoder, b.segment, 6 ) ) {
		int32_t eset = av1_tx_set_index [ b.is_inter ? 1 : 0 ] [ set ];
		int32_t square = av1_tx_size_sqr [ size ];
		int32_t count = av1_tx_set_count [ set ];

		if ( b.is_inter ) {
			type = av1_tx_inverse [ set ] [ av1_read ( decoder, lane, lane.cdfs.inter_tx [ eset ] [ square ], count ) ];
		} else {
			int32_t mode = b.filter_intra ? av1_filter_intra_dir [ b.filter_intra_mode ] : b.y_mode;

			type = av1_tx_inverse [ set ] [ av1_read ( decoder, lane, lane.cdfs.intra_tx [ eset ] [ square ] [ mode ], count ) ];
		}
	}

	int32_t w4 = av1_tx_wide [ size ] >> 2;
	int32_t h4 = av1_tx_high [ size ] >> 2;

	for ( int32_t i = 0; i < h4; i++ )
		for ( int32_t j = 0; j < w4; j++ )
			if ( block_y + i < header.mi_rows && block_x + j < header.mi_cols )
				decoder.tx_types [ ( block_y + i ) * header.mi_cols + block_x + j ] = static_cast < uint8_t > ( type );
}

int32_t media::av1_lower_context ( const uint8_t* levels, int32_t index, int32_t bhl, int32_t size, int32_t type_class ) {
	const uint8_t* nb = levels + index + ( ( index >> bhl ) << 2 );
	int32_t stride = ( 1 << bhl ) + 4;
	int32_t mag = 0;

	if ( type_class == 0 ) {
		if ( index == 0 )
			return 0;

		mag = base::least ( static_cast < int32_t > ( nb [ stride ] ), 3 ) + base::least ( static_cast < int32_t > ( nb [ 1 ] ), 3 ) + base::least ( static_cast < int32_t > ( nb [ stride + 1 ] ), 3 ) + base::least ( static_cast < int32_t > ( nb [ 2 * stride ] ), 3 ) + base::least ( static_cast < int32_t > ( nb [ 2 ] ), 3 );

		int32_t context = base::least ( ( mag + 1 ) >> 1, 4 );

		return context + av1_nz_offsets [ size ] [ index ];
	}

	if ( type_class == 2 ) {
		mag = base::least ( static_cast < int32_t > ( nb [ stride ] ), 3 ) + base::least ( static_cast < int32_t > ( nb [ 1 ] ), 3 ) + base::least ( static_cast < int32_t > ( nb [ 2 ] ), 3 ) + base::least ( static_cast < int32_t > ( nb [ 3 ] ), 3 ) + base::least ( static_cast < int32_t > ( nb [ 4 ] ), 3 );

		return base::least ( ( mag + 1 ) >> 1, 4 ) + av1_nz_1d [ index & ( ( 1 << bhl ) - 1 ) ];
	}

	mag = base::least ( static_cast < int32_t > ( nb [ stride ] ), 3 ) + base::least ( static_cast < int32_t > ( nb [ 1 ] ), 3 ) + base::least ( static_cast < int32_t > ( nb [ 2 * stride ] ), 3 ) + base::least ( static_cast < int32_t > ( nb [ 3 * stride ] ), 3 ) + base::least ( static_cast < int32_t > ( nb [ 4 * stride ] ), 3 );

	return base::least ( ( mag + 1 ) >> 1, 4 ) + av1_nz_1d [ index >> bhl ];
}

int32_t media::av1_range_context ( const uint8_t* levels, int32_t index, int32_t bhl, int32_t type_class ) {
	int32_t col = index >> bhl;
	int32_t row = index & ( ( 1 << bhl ) - 1 );
	int32_t stride = ( 1 << bhl ) + 4;
	const uint8_t* lv = levels + index + ( col << 2 );
	const uint8_t* lvs = lv + stride;
	int32_t mag = lv [ 1 ] + lvs [ 0 ];

	if ( type_class == 0 ) {
		mag += lvs [ 1 ];
		mag = base::least ( ( mag + 1 ) >> 1, 6 );

		if ( index == 0 )
			return mag;

		if ( ( row | col ) < 2 )
			return mag + 7;
	} else if ( type_class == 1 ) {
		mag += lvs [ stride ];
		mag = base::least ( ( mag + 1 ) >> 1, 6 );

		if ( index == 0 )
			return mag;

		if ( col == 0 )
			return mag + 7;
	} else {
		mag += lv [ 2 ];
		mag = base::least ( ( mag + 1 ) >> 1, 6 );

		if ( index == 0 )
			return mag;

		if ( row == 0 )
			return mag + 7;
	}

	return mag + 14;
}

int32_t media::av1_golomb ( av1_decoder& decoder, av1_lane& lane ) {
	int32_t length = 0;
	int32_t bit = 0;

	while ( !bit ) {
		bit = av1_literal ( lane.symbols, 1 );

		if ( ++length > 20 ) {
			lane.corrupt = true;

			return 0;
		}
	}

	int32_t x = 1;

	for ( int32_t i = 0; i < length - 1; i++ )
		x = ( x << 1 ) + av1_literal ( lane.symbols, 1 );

	return x - 1;
}

int32_t media::av1_coeffs ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t x4, int32_t y4, int32_t size, int32_t block_x, int32_t block_y ) {
	const av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;
	av1_block& b = lane.block;
	av1_cdfs& cdfs = lane.cdfs;
	int32_t sx = plane ? sequence.sub_x : 0;
	int32_t sy = plane ? sequence.sub_y : 0;
	int32_t w4 = av1_tx_wide [ size ] >> 2;
	int32_t h4 = av1_tx_high [ size ] >> 2;
	int32_t plane_size = av1_subsampled [ b.size ] [ sx ] [ sy ];
	int32_t width = base::least ( 32, static_cast < int32_t > ( av1_tx_wide [ size ] ) );
	int32_t height = base::least ( 32, static_cast < int32_t > ( av1_tx_high [ size ] ) );
	int32_t bhl = height == 32 ? 5 : height == 16 ? 4 : height == 8 ? 3 : 2;
	uint8_t* above = lane.above_level [ plane ].data ( ) + x4;
	uint8_t* left = lane.left_level [ plane ].data ( ) + y4;
	int32_t frame_w4 = ( ( header.mi_cols * 4 ) >> sx ) >> 2;
	int32_t frame_h4 = ( ( header.mi_rows * 4 ) >> sy ) >> 2;
	int32_t dc_sign = 0;

	for ( int32_t k = 0; k < w4; k++ ) {
		int32_t sign = above [ k ] >> 3;

		dc_sign += sign == 1 ? -1 : sign == 2 ? 1 : 0;
	}

	for ( int32_t k = 0; k < h4; k++ ) {
		int32_t sign = left [ k ] >> 3;

		dc_sign += sign == 1 ? -1 : sign == 2 ? 1 : 0;
	}

	int32_t dc_context = av1_dc_sign_contexts [ dc_sign + 32 ];
	int32_t skip_context = 0;

	if ( plane == 0 ) {
		if ( plane_size != av1_tx_to_block [ size ] ) {
			int32_t top = 0;
			int32_t side = 0;

			for ( int32_t k = 0; k < w4; k++ )
				top |= above [ k ];

			for ( int32_t k = 0; k < h4; k++ )
				side |= left [ k ];

			top = base::least ( top & 7, 4 );
			side = base::least ( side & 7, 4 );
			skip_context = av1_skip_contexts [ top ] [ side ];
		}
	} else {
		int32_t above_any = 0;
		int32_t left_any = 0;

		for ( int32_t k = 0; k < w4; k++ )
			above_any |= above [ k ] != 0 ? 1 : 0;

		for ( int32_t k = 0; k < h4; k++ )
			left_any |= left [ k ] != 0 ? 1 : 0;

		int32_t plane_pels = av1_wide_log2 [ plane_size ] + av1_high_log2 [ plane_size ];
		int32_t tx_pels = av1_wide_log2 [ av1_tx_to_block [ size ] ] + av1_high_log2 [ av1_tx_to_block [ size ] ];

		skip_context = above_any + left_any + ( plane_pels > tx_pels ? 10 : 7 );
	}

	int32_t txs = ( av1_tx_size_sqr [ size ] + av1_tx_size_sqr_up [ size ] + 1 ) >> 1;
	int32_t plane_type = plane ? 1 : 0;
	bool all_zero = av1_read ( decoder, lane, cdfs.txb_skip [ txs ] [ skip_context ], 2 ) != 0;
	int32_t level_context = 0;

	if ( all_zero ) {
		if ( plane == 0 ) {
			for ( int32_t i = 0; i < h4; i++ )
				for ( int32_t j = 0; j < w4; j++ )
					if ( block_y + i < header.mi_rows && block_x + j < header.mi_cols )
						decoder.tx_types [ ( block_y + i ) * header.mi_cols + block_x + j ] = 0;
		}
	} else {
		if ( plane == 0 )
			av1_read_tx_type ( decoder, lane, size, block_x, block_y );

		int32_t type = av1_compute_tx_type ( decoder, lane, plane, size, block_x, block_y );
		int32_t type_class = av1_tx_class [ type ];
		const int16_t* scan = av1_scan ( size, type );
		int32_t area = width * height;
		int32_t eob_size = area == 16 ? 0 : area == 32 ? 1 : area == 64 ? 2 : area == 128 ? 3 : area == 256 ? 4 : area == 512 ? 5 : 6;
		int32_t eob_context = type_class == 0 ? 0 : 1;
		int32_t eob_pt = 1;

		switch ( eob_size ) {
			case 0:
				eob_pt = av1_read ( decoder, lane, cdfs.eob16 [ plane_type ] [ eob_context ], 5 ) + 1;
				break;
			case 1:
				eob_pt = av1_read ( decoder, lane, cdfs.eob32 [ plane_type ] [ eob_context ], 6 ) + 1;
				break;
			case 2:
				eob_pt = av1_read ( decoder, lane, cdfs.eob64 [ plane_type ] [ eob_context ], 7 ) + 1;
				break;
			case 3:
				eob_pt = av1_read ( decoder, lane, cdfs.eob128 [ plane_type ] [ eob_context ], 8 ) + 1;
				break;
			case 4:
				eob_pt = av1_read ( decoder, lane, cdfs.eob256 [ plane_type ] [ eob_context ], 9 ) + 1;
				break;
			case 5:
				eob_pt = av1_read ( decoder, lane, cdfs.eob512 [ plane_type ] [ eob_context ], 10 ) + 1;
				break;
			default:
				eob_pt = av1_read ( decoder, lane, cdfs.eob1024 [ plane_type ] [ eob_context ], 11 ) + 1;
				break;
		}

		int32_t extra = 0;
		int32_t offset_bits = av1_eob_bits [ eob_pt ];

		if ( offset_bits > 0 ) {
			if ( av1_read ( decoder, lane, cdfs.eob_extra [ txs ] [ plane_type ] [ eob_pt - 3 ], 2 ) )
				extra += 1 << ( offset_bits - 1 );

			for ( int32_t i = 1; i < offset_bits; i++ )
				if ( av1_literal ( lane.symbols, 1 ) )
					extra += 1 << ( offset_bits - 1 - i );
		}

		int32_t eob = av1_eob_start [ eob_pt ];

		if ( eob > 2 )
			eob += extra;

		uint8_t levels [ ( 32 + 4 ) * ( 32 + 4 ) + 16 ] = { };

		{
			int32_t c = eob - 1;
			int32_t pos = scan [ c ];
			int32_t context = c == 0 ? 0 : c <= ( ( width << bhl ) >> 3 ) ? 1 : c <= ( ( width << bhl ) >> 2 ) ? 2 : 3;
			int32_t level = av1_read ( decoder, lane, cdfs.base_eob [ txs ] [ plane_type ] [ context ], 3 ) + 1;

			if ( level > 2 ) {
				int32_t col = pos >> bhl;
				int32_t row = pos & ( ( 1 << bhl ) - 1 );
				int32_t range = 14;

				if ( c == 0 )
					range = 0;
				else if ( ( type_class == 0 && ( row | col ) < 2 ) || ( type_class == 1 && col == 0 ) || ( type_class == 2 && row == 0 ) )
					range = 7;

				uint16_t* cdf = cdfs.lps [ base::least ( txs, 3 ) ] [ plane_type ] [ range ];

				for ( int32_t idx = 0; idx < 12; idx += 3 ) {
					int32_t k = av1_read ( decoder, lane, cdf, 4 );

					level += k;

					if ( k < 3 )
						break;
				}
			}

			levels [ pos + ( ( pos >> bhl ) << 2 ) ] = static_cast < uint8_t > ( level );
		}

		for ( int32_t c = eob - 2; c >= 0; c-- ) {
			int32_t pos = scan [ c ];
			int32_t context = av1_lower_context ( levels, pos, bhl, size, type_class );
			int32_t level = av1_read ( decoder, lane, cdfs.base [ txs ] [ plane_type ] [ context ], 4 );

			if ( level > 2 ) {
				uint16_t* cdf = cdfs.lps [ base::least ( txs, 3 ) ] [ plane_type ] [ av1_range_context ( levels, pos, bhl, type_class ) ];

				for ( int32_t idx = 0; idx < 12; idx += 3 ) {
					int32_t k = av1_read ( decoder, lane, cdf, 4 );

					level += k;

					if ( k < 3 )
						break;
				}
			}

			levels [ pos + ( ( pos >> bhl ) << 2 ) ] = static_cast < uint8_t > ( level );
		}

		int32_t q = av1_qindex ( decoder, false, b.segment, lane.current_q );
		int32_t depth = sequence.depth;
		int32_t dc_delta = header.delta_q [ plane ] [ 0 ];
		int32_t ac_delta = plane ? header.delta_q [ plane ] [ 1 ] : 0;
		int32_t dc_index = base::clamp ( q + dc_delta, 0, 255 );
		int32_t ac_index = base::clamp ( q + ac_delta, 0, 255 );
		int32_t dequant [ 2 ] = { };

		if ( depth == 8 ) {
			dequant [ 0 ] = av1_dc_qlookup [ dc_index ];
			dequant [ 1 ] = av1_ac_qlookup [ ac_index ];
		} else if ( depth == 10 ) {
			dequant [ 0 ] = av1_dc_qlookup_10 [ dc_index ];
			dequant [ 1 ] = av1_ac_qlookup_10 [ ac_index ];
		} else {
			dequant [ 0 ] = av1_dc_qlookup_12 [ dc_index ];
			dequant [ 1 ] = av1_ac_qlookup_12 [ ac_index ];
		}

		int32_t qm_level = header.seg_qm [ plane ] [ b.segment ];
		const uint8_t* matrix = nullptr;

		if ( qm_level < 15 && type < 9 )
			matrix = av1_quant_matrix [ qm_level ] [ plane ? 1 : 0 ] + av1_qm_offset ( av1_adjusted_tx ( size ) );

		int32_t pels = av1_tx_wide [ size ] * av1_tx_high [ size ];
		int32_t shift = ( pels > 256 ? 1 : 0 ) + ( pels > 1024 ? 1 : 0 );
		int32_t high = ( 1 << ( 7 + depth ) ) - 1;
		int32_t low = -( 1 << ( 7 + depth ) );
		int32_t cumulative = 0;
		int32_t dc_value = 0;

		for ( int32_t i = 0; i < width * height; i++ )
			lane.coefficients [ i ] = 0;

		for ( int32_t c = 0; c < eob; c++ ) {
			int32_t pos = scan [ c ];
			int32_t level = levels [ pos + ( ( pos >> bhl ) << 2 ) ];

			if ( !level )
				continue;

			int32_t sign = c == 0 ? av1_read ( decoder, lane, cdfs.dc_sign [ plane_type ] [ dc_context ], 2 ) : av1_literal ( lane.symbols, 1 );

			if ( level >= 15 )
				level += av1_golomb ( decoder, lane );

			if ( c == 0 )
				dc_value = sign ? -level : level;

			level &= 0xfffff;
			cumulative += level;

			int32_t dqv = dequant [ pos != 0 ? 1 : 0 ];

			if ( matrix )
				dqv = ( matrix [ pos ] * dqv + 16 ) >> 5;

			int32_t value = static_cast < int32_t > ( ( static_cast < int64_t > ( level ) * dqv ) & 0xffffff ) >> shift;

			if ( sign )
				value = -value;

			lane.coefficients [ pos ] = base::clamp ( value, low, high );
		}

		lane.tx_type = type;
		level_context = base::least ( cumulative, 7 );
		level_context += ( ( dc_value < 0 ? 1 : 0 ) + ( dc_value > 0 ? 2 : 0 ) ) << 3;

		for ( int32_t k = 0; k < w4; k++ )
			above [ k ] = x4 + k < frame_w4 ? static_cast < uint8_t > ( level_context ) : 0;

		for ( int32_t k = 0; k < h4; k++ )
			left [ k ] = y4 + k < frame_h4 ? static_cast < uint8_t > ( level_context ) : 0;

		return eob;
	}

	for ( int32_t k = 0; k < w4; k++ )
		above [ k ] = 0;

	for ( int32_t k = 0; k < h4; k++ )
		left [ k ] = 0;

	return 0;
}