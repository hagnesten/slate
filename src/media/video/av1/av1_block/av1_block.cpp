#include "media/video/av1/av1_block/av1_block.h"
#include "media/video/av1/av1_modes/av1_modes.h"
#include "media/video/av1/av1_recon/av1_recon.h"
#include "media/video/av1/av1_lookup/av1_lookup.h"
#include "base/math/math.h"

void media::av1_read_tx_size ( av1_decoder& decoder, av1_lane& lane, bool allow_select ) {
	av1_block& b = lane.block;

	if ( b.lossless ) {
		b.tx_size = 0;

		return;
	}

	b.tx_size = av1_max_tx_rect [ b.size ];

	int32_t depth = av1_max_tx_depth [ b.size ];

	if ( b.size > av1_block_4x4 && allow_select && decoder.header.tx_mode == 2 ) {
		int32_t category = depth - 1;
		int32_t symbols = base::least ( depth, 2 ) + 1;
		int32_t read = av1_read ( decoder, lane, lane.cdfs.tx_size [ category ] [ av1_tx_context ( decoder, lane ) ], symbols );

		for ( int32_t i = 0; i < read; i++ )
			b.tx_size = av1_split_tx [ b.tx_size ];
	}
}

int32_t media::av1_tx_context ( av1_decoder& decoder, av1_lane& lane ) {
	av1_block& b = lane.block;
	int32_t max_tx = av1_max_tx_rect [ b.size ];
	int32_t above = 0;
	int32_t left = 0;

	if ( b.avail_u ) {
		const av1_mi& mi = av1_mi_at ( decoder, b.row - 1, b.col );

		above = mi.is_inter ? av1_block_wide [ mi.size ] : ( mi.skip && mi.is_inter ? av1_block_wide [ mi.size ] : av1_tx_wide [ mi.inter_tx ] );
		above = above >= av1_tx_wide [ max_tx ] ? 1 : 0;
	}

	if ( b.avail_l ) {
		const av1_mi& mi = av1_mi_at ( decoder, b.row, b.col - 1 );

		left = mi.is_inter ? av1_block_high [ mi.size ] : av1_tx_high [ mi.inter_tx ];
		left = left >= av1_tx_high [ max_tx ] ? 1 : 0;
	}

	return above + left;
}

void media::av1_read_var_tx ( av1_decoder& decoder, av1_lane& lane, int32_t row, int32_t col, int32_t size, int32_t depth ) {
	const av1_header& header = decoder.header;
	av1_block& b = lane.block;

	if ( row >= header.mi_rows || col >= header.mi_cols )
		return;

	bool split = false;

	if ( size != 0 && depth != 2 ) {
		int32_t above_width = 64;
		int32_t left_height = 64;

		if ( row == b.row ) {
			if ( b.avail_u ) {
				const av1_mi& mi = av1_mi_at ( decoder, row - 1, col );

				above_width = mi.skip && mi.is_inter ? av1_block_wide [ mi.size ] : av1_tx_wide [ mi.inter_tx ];
			}
		} else {
			above_width = av1_tx_wide [ av1_mi_at ( decoder, row - 1, col ).inter_tx ];
		}

		if ( col == b.col ) {
			if ( b.avail_l ) {
				const av1_mi& mi = av1_mi_at ( decoder, row, col - 1 );

				left_height = mi.skip && mi.is_inter ? av1_block_high [ mi.size ] : av1_tx_high [ mi.inter_tx ];
			}
		} else {
			left_height = av1_tx_high [ av1_mi_at ( decoder, row, col - 1 ).inter_tx ];
		}

		int32_t above = above_width < av1_tx_wide [ size ] ? 1 : 0;
		int32_t left = left_height < av1_tx_high [ size ] ? 1 : 0;
		int32_t largest = base::most ( av1_block_wide [ b.size ], av1_block_high [ b.size ] );
		int32_t max_square = largest >= 64 ? 4 : largest >= 32 ? 3 : largest >= 16 ? 2 : largest >= 8 ? 1 : 0;
		int32_t category = ( ( av1_tx_size_sqr_up [ size ] != max_square && max_square > 1 ) ? 1 : 0 ) + ( 4 - max_square ) * 2;

		split = av1_read ( decoder, lane, lane.cdfs.txfm_split [ category * 3 + above + left ], 2 ) != 0;
	}

	int32_t w4 = av1_tx_wide [ size ] >> 2;
	int32_t h4 = av1_tx_high [ size ] >> 2;

	if ( split ) {
		int32_t sub = av1_split_tx [ size ];
		int32_t step_w = av1_tx_wide [ sub ] >> 2;
		int32_t step_h = av1_tx_high [ sub ] >> 2;

		for ( int32_t i = 0; i < h4; i += step_h )
			for ( int32_t j = 0; j < w4; j += step_w )
				av1_read_var_tx ( decoder, lane, row + i, col + j, sub, depth + 1 );

		return;
	}

	for ( int32_t i = 0; i < h4; i++ )
		for ( int32_t j = 0; j < w4; j++ )
			if ( row + i < header.mi_rows && col + j < header.mi_cols )
				av1_mi_at ( decoder, row + i, col + j ).inter_tx = static_cast < uint8_t > ( size );

	b.tx_size = size;
}

void media::av1_block_tx_size ( av1_decoder& decoder, av1_lane& lane ) {
	const av1_header& header = decoder.header;
	av1_block& b = lane.block;

	if ( header.tx_mode == 2 && b.size > av1_block_4x4 && b.is_inter && !b.skip && !b.lossless ) {
		int32_t max_tx = av1_max_tx_rect [ b.size ];
		int32_t step_w = av1_tx_wide [ max_tx ] >> 2;
		int32_t step_h = av1_tx_high [ max_tx ] >> 2;

		for ( int32_t row = b.row; row < b.row + b.h4; row += step_h )
			for ( int32_t col = b.col; col < b.col + b.w4; col += step_w )
				av1_read_var_tx ( decoder, lane, row, col, max_tx, 0 );

		return;
	}

	av1_read_tx_size ( decoder, lane, !b.skip || !b.is_inter );

	for ( int32_t row = b.row; row < b.row + b.h4 && row < header.mi_rows; row++ )
		for ( int32_t col = b.col; col < b.col + b.w4 && col < header.mi_cols; col++ )
			av1_mi_at ( decoder, row, col ).inter_tx = static_cast < uint8_t > ( b.tx_size );
}

int32_t media::av1_color_context ( const uint8_t* map, int32_t stride, int32_t row, int32_t col, int32_t count, uint8_t* order ) {
	int32_t scores [ 8 ] = { };

	for ( int32_t i = 0; i < 8; i++ )
		order [ i ] = static_cast < uint8_t > ( i );

	if ( col > 0 )
		scores [ map [ row * stride + col - 1 ] ] += 2;

	if ( row > 0 && col > 0 )
		scores [ map [ ( row - 1 ) * stride + col - 1 ] ] += 1;

	if ( row > 0 )
		scores [ map [ ( row - 1 ) * stride + col ] ] += 2;

	for ( int32_t i = 0; i < 3; i++ ) {
		int32_t best = scores [ i ];
		int32_t best_index = i;

		for ( int32_t j = i + 1; j < count; j++ ) {
			if ( scores [ j ] > best ) {
				best = scores [ j ];
				best_index = j;
			}
		}

		if ( best_index != i ) {
			uint8_t best_order = order [ best_index ];

			for ( int32_t k = best_index; k > i; k-- ) {
				scores [ k ] = scores [ k - 1 ];
				order [ k ] = order [ k - 1 ];
			}

			scores [ i ] = best;
			order [ i ] = best_order;
		}
	}

	int32_t hash = scores [ 0 ] * 1 + scores [ 1 ] * 2 + scores [ 2 ] * 2;

	return av1_palette_context [ hash ];
}

void media::av1_palette_tokens ( av1_decoder& decoder, av1_lane& lane ) {
	const av1_header& header = decoder.header;
	av1_block& b = lane.block;

	for ( int32_t plane = 0; plane < 2; plane++ ) {
		int32_t count = plane == 0 ? b.palette_y : b.palette_uv;

		if ( count == 0 )
			continue;

		int32_t sx = plane ? decoder.sequence.sub_x : 0;
		int32_t sy = plane ? decoder.sequence.sub_y : 0;
		int32_t block_w = av1_block_wide [ b.size ] >> sx;
		int32_t block_h = av1_block_high [ b.size ] >> sy;
		int32_t screen_w = base::least ( block_w, ( ( header.mi_cols - b.col ) * 4 ) >> sx );
		int32_t screen_h = base::least ( block_h, ( ( header.mi_rows - b.row ) * 4 ) >> sy );

		if ( plane && block_w < 4 ) {
			block_w += 2;
			screen_w += 2;
		}

		if ( plane && block_h < 4 ) {
			block_h += 2;
			screen_h += 2;
		}

		uint8_t* map = lane.color_map [ plane ];
		int32_t stride = block_w;
		uint8_t order [ 8 ] = { };

		map [ 0 ] = static_cast < uint8_t > ( av1_read_ns ( decoder, lane, count ) );

		for ( int32_t i = 1; i < screen_h + screen_w - 1; i++ ) {
			for ( int32_t j = base::least ( i, screen_w - 1 ); j >= base::most ( 0, i - screen_h + 1 ); j-- ) {
				int32_t context = av1_color_context ( map, stride, i - j, j, count, order );
				uint16_t* cdf = plane == 0 ? lane.cdfs.palette_y_color [ count - 2 ] [ context ] : lane.cdfs.palette_uv_color [ count - 2 ] [ context ];
				int32_t index = av1_read ( decoder, lane, cdf, count );

				map [ ( i - j ) * stride + j ] = order [ index ];
			}
		}

		for ( int32_t i = 0; i < screen_h; i++ )
			for ( int32_t j = screen_w; j < block_w; j++ )
				map [ i * stride + j ] = map [ i * stride + screen_w - 1 ];

		for ( int32_t i = screen_h; i < block_h; i++ )
			for ( int32_t j = 0; j < block_w; j++ )
				map [ i * stride + j ] = map [ ( screen_h - 1 ) * stride + j ];
	}
}

void media::av1_reset_block_context ( av1_decoder& decoder, av1_lane& lane ) {
	av1_block& b = lane.block;
	int32_t planes = b.has_chroma ? 3 : 1;

	for ( int32_t plane = 0; plane < planes; plane++ ) {
		int32_t sx = plane ? decoder.sequence.sub_x : 0;
		int32_t sy = plane ? decoder.sequence.sub_y : 0;

		for ( int32_t i = b.col >> sx; i < ( ( b.col + b.w4 ) >> sx ) && i < lane.above_level [ plane ].count ( ); i++ ) {
			lane.above_level [ plane ] [ i ] = 0;
			lane.above_dc [ plane ] [ i ] = 0;
		}

		for ( int32_t i = b.row >> sy; i < ( ( b.row + b.h4 ) >> sy ) && i < lane.left_level [ plane ].count ( ); i++ ) {
			lane.left_level [ plane ] [ i ] = 0;
			lane.left_dc [ plane ] [ i ] = 0;
		}
	}
}

void media::av1_store_block ( av1_decoder& decoder, av1_lane& lane ) {
	const av1_header& header = decoder.header;
	av1_block& b = lane.block;

	for ( int32_t y = 0; y < b.h4 && b.row + y < header.mi_rows; y++ ) {
		for ( int32_t x = 0; x < b.w4 && b.col + x < header.mi_cols; x++ ) {
			int32_t index = ( b.row + y ) * header.mi_cols + b.col + x;
			av1_mi& mi = decoder.mis [ index ];

			mi.size = static_cast < uint8_t > ( b.size );
			mi.y_mode = static_cast < uint8_t > ( b.y_mode );

			if ( b.ref [ 0 ] == 0 && b.has_chroma )
				mi.uv_mode = static_cast < uint8_t > ( b.uv_mode );

			mi.skip = b.skip ? 1 : 0;
			mi.skip_mode = b.skip_mode ? 1 : 0;
			mi.is_inter = b.is_inter ? 1 : 0;
			mi.intrabc = b.intrabc ? 1 : 0;
			mi.segment = static_cast < uint8_t > ( b.segment );
			mi.tx_size = static_cast < uint8_t > ( b.tx_size );
			mi.palette [ 0 ] = static_cast < uint8_t > ( b.palette_y );
			mi.palette [ 1 ] = static_cast < uint8_t > ( b.palette_uv );
			mi.interp [ 0 ] = static_cast < uint8_t > ( b.interp [ 0 ] );
			mi.interp [ 1 ] = static_cast < uint8_t > ( b.interp [ 1 ] );
			mi.comp_group = static_cast < uint8_t > ( b.comp_group );
			mi.compound_idx = static_cast < uint8_t > ( b.compound_idx );
			mi.motion_mode = static_cast < uint8_t > ( b.motion_mode );
			mi.ref [ 0 ] = static_cast < int8_t > ( b.ref [ 0 ] );
			mi.ref [ 1 ] = static_cast < int8_t > ( b.ref [ 1 ] );

			for ( int32_t k = 0; k < 2; k++ ) {
				mi.mv [ k ] [ 0 ] = static_cast < int16_t > ( b.is_inter ? b.mv [ k ] [ 0 ] : 0 );
				mi.mv [ k ] [ 1 ] = static_cast < int16_t > ( b.is_inter ? b.mv [ k ] [ 1 ] : 0 );
			}

			for ( int32_t k = 0; k < 4; k++ )
				mi.delta_lf [ k ] = static_cast < int8_t > ( lane.delta_lf [ k ] );

			decoder.segment_map [ index ] = static_cast < uint8_t > ( b.segment );

			for ( int32_t plane = 0; plane < 2; plane++ )
				for ( int32_t k = 0; k < 8; k++ )
					decoder.mi_palette [ ( index * 2 + plane ) * 8 + k ] = b.palette_colors [ plane ] [ k ];
		}
	}
}

void media::av1_decode_block ( av1_decoder& decoder, av1_lane& lane, int32_t row, int32_t col, int32_t size, int32_t partition ) {
	const av1_sequence& sequence = decoder.sequence;
	av1_block& b = lane.block;

	b.row = row;
	b.col = col;
	b.size = size;
	b.partition = partition;
	b.w4 = av1_block_wide [ size ] >> 2;
	b.h4 = av1_block_high [ size ] >> 2;

	if ( b.h4 == 1 && sequence.sub_y && ( row & 1 ) == 0 )
		b.has_chroma = false;
	else if ( b.w4 == 1 && sequence.sub_x && ( col & 1 ) == 0 )
		b.has_chroma = false;
	else
		b.has_chroma = !sequence.mono;

	b.avail_u = av1_inside ( decoder, lane, row - 1, col );
	b.avail_l = av1_inside ( decoder, lane, row, col - 1 );
	b.avail_u_chroma = b.avail_u;
	b.avail_l_chroma = b.avail_l;

	if ( b.has_chroma ) {
		if ( sequence.sub_y && b.h4 == 1 )
			b.avail_u_chroma = av1_inside ( decoder, lane, row - 2, col );

		if ( sequence.sub_x && b.w4 == 1 )
			b.avail_l_chroma = av1_inside ( decoder, lane, row, col - 2 );
	} else {
		b.avail_u_chroma = false;
		b.avail_l_chroma = false;
	}

	b.palette_y = 0;
	b.palette_uv = 0;
	b.mv [ 0 ] [ 0 ] = b.mv [ 0 ] [ 1 ] = 0;
	b.mv [ 1 ] [ 0 ] = b.mv [ 1 ] [ 1 ] = 0;
	b.interp [ 0 ] = 0;
	b.interp [ 1 ] = 0;
	b.comp_group = 0;
	b.compound_idx = 1;
	b.cfl_u = 0;
	b.cfl_v = 0;
	b.angle_y = 0;
	b.angle_uv = 0;

	if ( decoder.header.intra )
		av1_intra_frame_info ( decoder, lane );
	else
		av1_inter_frame_info ( decoder, lane );

	av1_palette_tokens ( decoder, lane );
	av1_block_tx_size ( decoder, lane );

	if ( b.skip )
		av1_reset_block_context ( decoder, lane );

	av1_store_block ( decoder, lane );
	av1_compute_prediction ( decoder, lane );
	av1_residual ( decoder, lane );
}

int32_t media::av1_read_partition ( av1_decoder& decoder, av1_lane& lane, int32_t row, int32_t col, int32_t size, bool has_rows, bool has_cols ) {
	int32_t bsl = av1_wide_log2 [ size ];
	bool above = false;
	bool left = false;

	if ( av1_inside ( decoder, lane, row - 1, col ) )
		above = av1_wide_log2 [ av1_mi_at ( decoder, row - 1, col ).size ] < bsl;

	if ( av1_inside ( decoder, lane, row, col - 1 ) )
		left = av1_high_log2 [ av1_mi_at ( decoder, row, col - 1 ).size ] < bsl;

	int32_t context = ( left ? 2 : 0 ) + ( above ? 1 : 0 ) + ( bsl - 1 ) * 4;
	uint16_t* cdf = lane.cdfs.partition [ context ];
	int32_t symbols = size == av1_block_8x8 ? 4 : size == av1_block_128x128 ? 8 : 10;

	if ( has_rows && has_cols )
		return av1_read ( decoder, lane, cdf, symbols );

	constexpr int32_t vertical_like [ 6 ] = { av1_partition_vert, av1_partition_split, av1_partition_horz_a, av1_partition_vert_a, av1_partition_vert_b, av1_partition_vert_4 };
	constexpr int32_t horizontal_like [ 6 ] = { av1_partition_horz, av1_partition_split, av1_partition_horz_a, av1_partition_horz_b, av1_partition_vert_a, av1_partition_horz_4 };
	const int32_t* gather = has_cols ? vertical_like : horizontal_like;
	int32_t sum = 0;

	for ( int32_t k = 0; k < 6; k++ ) {
		int32_t element = gather [ k ];

		if ( element >= symbols )
			continue;

		sum += cdf [ element ] - ( element > 0 ? cdf [ element - 1 ] : 0 );
	}

	uint16_t binary [ 3 ] = { static_cast < uint16_t > ( 32768 - sum ), 32768, 0 };
	bool adapt = lane.symbols.adapt;

	lane.symbols.adapt = false;

	int32_t bit = av1_symbol ( lane.symbols, binary, 2 );

	lane.symbols.adapt = adapt;

	if ( has_cols )
		return bit ? av1_partition_split : av1_partition_horz;

	return bit ? av1_partition_split : av1_partition_vert;
}

void media::av1_decode_partition ( av1_decoder& decoder, av1_lane& lane, int32_t row, int32_t col, int32_t size ) {
	const av1_header& header = decoder.header;

	if ( row >= header.mi_rows || col >= header.mi_cols || lane.corrupt )
		return;

	int32_t n4 = av1_block_wide [ size ] >> 2;
	int32_t half = n4 >> 1;
	int32_t quarter = half >> 1;
	bool has_rows = row + half < header.mi_rows;
	bool has_cols = col + half < header.mi_cols;
	int32_t partition = av1_partition_split;

	if ( size < av1_block_8x8 )
		partition = av1_partition_none;
	else if ( has_rows || has_cols )
		partition = av1_read_partition ( decoder, lane, row, col, size, has_rows, has_cols );

	int32_t sub = av1_partition_subsize [ partition ] [ size ];
	int32_t split = av1_partition_subsize [ av1_partition_split ] [ size ];

	if ( sub == 255 ) {
		lane.corrupt = true;

		return;
	}

	switch ( partition ) {
		case av1_partition_none:
			av1_decode_block ( decoder, lane, row, col, sub, partition );
			break;
		case av1_partition_horz:
			av1_decode_block ( decoder, lane, row, col, sub, partition );

			if ( has_rows )
				av1_decode_block ( decoder, lane, row + half, col, sub, partition );

			break;
		case av1_partition_vert:
			av1_decode_block ( decoder, lane, row, col, sub, partition );

			if ( has_cols )
				av1_decode_block ( decoder, lane, row, col + half, sub, partition );

			break;
		case av1_partition_split:
			av1_decode_partition ( decoder, lane, row, col, sub );
			av1_decode_partition ( decoder, lane, row, col + half, sub );
			av1_decode_partition ( decoder, lane, row + half, col, sub );
			av1_decode_partition ( decoder, lane, row + half, col + half, sub );
			break;
		case av1_partition_horz_a:
			av1_decode_block ( decoder, lane, row, col, split, partition );
			av1_decode_block ( decoder, lane, row, col + half, split, partition );
			av1_decode_block ( decoder, lane, row + half, col, sub, partition );
			break;
		case av1_partition_horz_b:
			av1_decode_block ( decoder, lane, row, col, sub, partition );
			av1_decode_block ( decoder, lane, row + half, col, split, partition );
			av1_decode_block ( decoder, lane, row + half, col + half, split, partition );
			break;
		case av1_partition_vert_a:
			av1_decode_block ( decoder, lane, row, col, split, partition );
			av1_decode_block ( decoder, lane, row + half, col, split, partition );
			av1_decode_block ( decoder, lane, row, col + half, sub, partition );
			break;
		case av1_partition_vert_b:
			av1_decode_block ( decoder, lane, row, col, sub, partition );
			av1_decode_block ( decoder, lane, row, col + half, split, partition );
			av1_decode_block ( decoder, lane, row + half, col + half, split, partition );
			break;
		case av1_partition_horz_4:
			for ( int32_t i = 0; i < 4; i++ )
				if ( i == 0 || row + quarter * i < header.mi_rows )
					av1_decode_block ( decoder, lane, row + quarter * i, col, sub, partition );

			break;
		default:
			for ( int32_t i = 0; i < 4; i++ )
				if ( i == 0 || col + quarter * i < header.mi_cols )
					av1_decode_block ( decoder, lane, row, col + quarter * i, sub, partition );

			break;
	}
}