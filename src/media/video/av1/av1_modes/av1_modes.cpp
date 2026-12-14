#include "media/video/av1/av1_modes/av1_modes.h"
#include "media/video/av1/av1_mvs/av1_mvs.h"
#include "media/video/av1/av1_lookup/av1_lookup.h"
#include "media/video/av1/av1_obu/av1_obu.h"
#include "base/math/math.h"

media::av1_mi& media::av1_mi_at ( av1_decoder& decoder, int32_t row, int32_t col ) {
	return decoder.mis [ row * decoder.header.mi_cols + col ];
}

bool media::av1_inside ( const av1_decoder& decoder, const av1_lane& lane, int32_t row, int32_t col ) {
	return col >= lane.tile_col_start && col < lane.tile_col_end && row >= lane.tile_row_start && row < lane.tile_row_end;
}

bool media::av1_feature ( const av1_decoder& decoder, int32_t segment, int32_t feature ) {
	return decoder.header.segments.enabled && decoder.header.segments.enabled_features [ segment ] [ feature ];
}

int32_t media::av1_read ( av1_decoder& decoder, av1_lane& lane, uint16_t* cdf, int32_t count ) {
	return av1_symbol ( lane.symbols, cdf, count );
}

int32_t media::av1_read_ns ( av1_decoder& decoder, av1_lane& lane, int32_t count ) {
	int32_t w = 0;

	while ( ( 1 << w ) <= count )
		w++;

	int32_t m = ( 1 << w ) - count;
	int32_t v = av1_literal ( lane.symbols, w - 1 );

	if ( v < m )
		return v;

	return ( v << 1 ) - m + av1_literal ( lane.symbols, 1 );
}

int32_t media::av1_neg_deinterleave ( int32_t diff, int32_t reference, int32_t top ) {
	if ( !reference )
		return diff;

	if ( reference >= top - 1 )
		return top - diff - 1;

	if ( 2 * reference < top ) {
		if ( diff <= 2 * reference )
			return diff & 1 ? reference + ( ( diff + 1 ) >> 1 ) : reference - ( diff >> 1 );

		return diff;
	}

	if ( diff <= 2 * ( top - reference - 1 ) )
		return diff & 1 ? reference + ( ( diff + 1 ) >> 1 ) : reference - ( diff >> 1 );

	return top - ( diff + 1 );
}

void media::av1_read_segment_id ( av1_decoder& decoder, av1_lane& lane ) {
	av1_block& b = lane.block;
	int32_t cols = decoder.header.mi_cols;
	int32_t up_left = b.avail_u && b.avail_l ? decoder.segment_map [ ( b.row - 1 ) * cols + b.col - 1 ] : -1;
	int32_t up = b.avail_u ? decoder.segment_map [ ( b.row - 1 ) * cols + b.col ] : -1;
	int32_t left = b.avail_l ? decoder.segment_map [ b.row * cols + b.col - 1 ] : -1;
	int32_t predicted = 0;

	if ( up == -1 )
		predicted = left == -1 ? 0 : left;
	else if ( left == -1 )
		predicted = up;
	else
		predicted = up_left == up ? up : left;

	if ( b.skip ) {
		b.segment = predicted;

		return;
	}

	int32_t context = 0;

	if ( up_left < 0 )
		context = 0;
	else if ( up_left == up && up_left == left )
		context = 2;
	else if ( up_left == up || up_left == left || up == left )
		context = 1;

	int32_t value = av1_read ( decoder, lane, lane.cdfs.segment_tree [ context ], 8 );
	int32_t top = decoder.header.segments.last_active + 1;

	b.segment = base::clamp ( av1_neg_deinterleave ( value, predicted, top ), 0, decoder.header.segments.last_active );
}

void media::av1_read_skip ( av1_decoder& decoder, av1_lane& lane ) {
	av1_block& b = lane.block;

	if ( decoder.header.segments.pre_skip && av1_feature ( decoder, b.segment, 6 ) ) {
		b.skip = true;

		return;
	}

	int32_t context = 0;

	if ( b.avail_u )
		context += av1_mi_at ( decoder, b.row - 1, b.col ).skip;

	if ( b.avail_l )
		context += av1_mi_at ( decoder, b.row, b.col - 1 ).skip;

	b.skip = av1_read ( decoder, lane, lane.cdfs.skip [ context ], 2 ) != 0;
}

void media::av1_read_cdef ( av1_decoder& decoder, av1_lane& lane ) {
	const av1_header& header = decoder.header;
	av1_block& b = lane.block;

	if ( b.skip || header.coded_lossless || !decoder.sequence.cdef || header.allow_intrabc )
		return;

	int32_t r = b.row >> 4;
	int32_t c = b.col >> 4;
	int8_t& slot = decoder.cdef_idx [ r * decoder.cdef_cols + c ];

	if ( slot != -1 )
		return;

	slot = static_cast < int8_t > ( av1_literal ( lane.symbols, header.cdef_bits ) );

	int32_t w4 = b.w4;
	int32_t h4 = b.h4;

	for ( int32_t y = b.row; y < b.row + h4; y += 16 )
		for ( int32_t x = b.col; x < b.col + w4; x += 16 )
			if ( ( y >> 4 ) * decoder.cdef_cols + ( x >> 4 ) < decoder.cdef_idx.count ( ) )
				decoder.cdef_idx [ ( y >> 4 ) * decoder.cdef_cols + ( x >> 4 ) ] = slot;
}

void media::av1_read_delta_q ( av1_decoder& decoder, av1_lane& lane ) {
	const av1_header& header = decoder.header;
	av1_block& b = lane.block;
	int32_t superblock = decoder.sequence.use_128 ? av1_block_128x128 : av1_block_64x64;

	if ( b.size == superblock && b.skip )
		return;

	if ( !lane.read_deltas )
		return;

	int32_t magnitude = av1_read ( decoder, lane, lane.cdfs.delta_q, 4 );

	if ( magnitude == 3 ) {
		int32_t bits = av1_literal ( lane.symbols, 3 ) + 1;

		magnitude = av1_literal ( lane.symbols, bits ) + ( 1 << bits ) + 1;
	}

	if ( magnitude ) {
		int32_t sign = av1_literal ( lane.symbols, 1 );
		int32_t reduced = sign ? -magnitude : magnitude;

		lane.current_q = base::clamp ( lane.current_q + ( reduced << header.delta_q_res ), 1, 255 );
	}
}

void media::av1_read_delta_lf ( av1_decoder& decoder, av1_lane& lane ) {
	const av1_header& header = decoder.header;
	av1_block& b = lane.block;
	int32_t superblock = decoder.sequence.use_128 ? av1_block_128x128 : av1_block_64x64;

	if ( b.size == superblock && b.skip )
		return;

	if ( !lane.read_deltas || !header.delta_lf_present )
		return;

	int32_t count = 1;

	if ( header.delta_lf_multi )
		count = decoder.sequence.mono ? 2 : 4;

	for ( int32_t i = 0; i < count; i++ ) {
		uint16_t* cdf = header.delta_lf_multi ? lane.cdfs.delta_lf_multi [ i ] : lane.cdfs.delta_lf;
		int32_t magnitude = av1_read ( decoder, lane, cdf, 4 );

		if ( magnitude == 3 ) {
			int32_t bits = av1_literal ( lane.symbols, 3 ) + 1;

			magnitude = av1_literal ( lane.symbols, bits ) + ( 1 << bits ) + 1;
		}

		if ( magnitude ) {
			int32_t sign = av1_literal ( lane.symbols, 1 );
			int32_t reduced = sign ? -magnitude : magnitude;

			lane.delta_lf [ i ] = base::clamp ( lane.delta_lf [ i ] + ( reduced << header.delta_lf_res ), -63, 63 );
		}
	}
}

void media::av1_read_cfl ( av1_decoder& decoder, av1_lane& lane ) {
	av1_block& b = lane.block;
	int32_t signs = av1_read ( decoder, lane, lane.cdfs.cfl_sign, 8 );
	int32_t sign_u = ( signs + 1 ) / 3;
	int32_t sign_v = ( signs + 1 ) % 3;

	b.cfl_u = 0;
	b.cfl_v = 0;

	if ( sign_u != 0 ) {
		int32_t value = av1_read ( decoder, lane, lane.cdfs.cfl_alpha [ ( sign_u - 1 ) * 3 + sign_v ], 16 ) + 1;

		b.cfl_u = sign_u == 1 ? -value : value;
	}

	if ( sign_v != 0 ) {
		int32_t value = av1_read ( decoder, lane, lane.cdfs.cfl_alpha [ ( sign_v - 1 ) * 3 + sign_u ], 16 ) + 1;

		b.cfl_v = sign_v == 1 ? -value : value;
	}
}

bool media::av1_cfl_allowed ( const av1_decoder& decoder, const av1_lane& lane ) {
	const av1_block& b = lane.block;
	const av1_sequence& sequence = decoder.sequence;

	if ( b.lossless )
		return av1_subsampled [ b.size ] [ sequence.sub_x ] [ sequence.sub_y ] == av1_block_4x4;

	return base::most ( av1_block_wide [ b.size ], av1_block_high [ b.size ] ) <= 32;
}

void media::av1_read_uv ( av1_decoder& decoder, av1_lane& lane ) {
	av1_block& b = lane.block;
	bool cfl = av1_cfl_allowed ( decoder, lane );

	b.uv_mode = av1_read ( decoder, lane, lane.cdfs.uv_mode [ cfl ? 1 : 0 ] [ b.y_mode ], cfl ? 14 : 13 );

	if ( b.uv_mode == av1_cfl_pred )
		av1_read_cfl ( decoder, lane );

	b.angle_uv = 0;

	if ( b.size >= av1_block_8x8 && b.uv_mode >= av1_v_pred && b.uv_mode <= av1_d67_pred )
		b.angle_uv = av1_read ( decoder, lane, lane.cdfs.angle_delta [ b.uv_mode - av1_v_pred ], 7 ) - 3;
}

int32_t media::av1_palette_cache ( av1_decoder& decoder, av1_lane& lane, int32_t plane, uint16_t* cache ) {
	av1_block& b = lane.block;
	int32_t above_count = 0;
	int32_t left_count = 0;
	const uint16_t* above = nullptr;
	const uint16_t* left = nullptr;

	if ( ( ( b.row * 4 ) % 64 ) && b.avail_u ) {
		int32_t index = ( b.row - 1 ) * decoder.header.mi_cols + b.col;

		above_count = decoder.mis [ index ].palette [ plane ];
		above = decoder.mi_palette.data ( ) + ( index * 2 + plane ) * 8;
	}

	if ( b.avail_l ) {
		int32_t index = b.row * decoder.header.mi_cols + b.col - 1;

		left_count = decoder.mis [ index ].palette [ plane ];
		left = decoder.mi_palette.data ( ) + ( index * 2 + plane ) * 8;
	}

	int32_t ai = 0;
	int32_t li = 0;
	int32_t n = 0;

	while ( ai < above_count && li < left_count ) {
		uint16_t above_color = above [ ai ];
		uint16_t left_color = left [ li ];

		if ( left_color < above_color ) {
			if ( n == 0 || left_color != cache [ n - 1 ] )
				cache [ n++ ] = left_color;

			li++;
		} else {
			if ( n == 0 || above_color != cache [ n - 1 ] )
				cache [ n++ ] = above_color;

			ai++;

			if ( left_color == above_color )
				li++;
		}
	}

	while ( ai < above_count ) {
		uint16_t value = above [ ai++ ];

		if ( n == 0 || value != cache [ n - 1 ] )
			cache [ n++ ] = value;
	}

	while ( li < left_count ) {
		uint16_t value = left [ li++ ];

		if ( n == 0 || value != cache [ n - 1 ] )
			cache [ n++ ] = value;
	}

	return n;
}

void media::av1_sort_colors ( uint16_t* colors, int32_t count ) {
	for ( int32_t i = 1; i < count; i++ ) {
		uint16_t value = colors [ i ];
		int32_t j = i - 1;

		while ( j >= 0 && colors [ j ] > value ) {
			colors [ j + 1 ] = colors [ j ];
			j--;
		}

		colors [ j + 1 ] = value;
	}
}

void media::av1_palette_mode_info ( av1_decoder& decoder, av1_lane& lane ) {
	av1_block& b = lane.block;
	int32_t depth = decoder.sequence.depth;
	int32_t high = ( 1 << depth ) - 1;
	int32_t size_context = av1_wide_log2 [ b.size ] + av1_high_log2 [ b.size ] - 2;
	uint16_t cache [ 16 ] = { };

	if ( b.y_mode == av1_dc_pred ) {
		int32_t context = 0;

		if ( b.avail_u && av1_mi_at ( decoder, b.row - 1, b.col ).palette [ 0 ] > 0 )
			context++;

		if ( b.avail_l && av1_mi_at ( decoder, b.row, b.col - 1 ).palette [ 0 ] > 0 )
			context++;

		if ( av1_read ( decoder, lane, lane.cdfs.palette_y_mode [ size_context ] [ context ], 2 ) ) {
			b.palette_y = av1_read ( decoder, lane, lane.cdfs.palette_y_size [ size_context ], 7 ) + 2;

			int32_t cached = av1_palette_cache ( decoder, lane, 0, cache );
			int32_t index = 0;

			for ( int32_t i = 0; i < cached && index < b.palette_y; i++ )
				if ( av1_literal ( lane.symbols, 1 ) )
					b.palette_colors [ 0 ] [ index++ ] = cache [ i ];

			if ( index < b.palette_y )
				b.palette_colors [ 0 ] [ index++ ] = static_cast < uint16_t > ( av1_literal ( lane.symbols, depth ) );

			int32_t bits = 0;

			if ( index < b.palette_y )
				bits = depth - 3 + av1_literal ( lane.symbols, 2 );

			while ( index < b.palette_y ) {
				int32_t delta = av1_literal ( lane.symbols, bits ) + 1;
				int32_t value = base::clamp ( b.palette_colors [ 0 ] [ index - 1 ] + delta, 0, high );
				int32_t range = ( 1 << depth ) - value - 1;
				int32_t need = 0;

				b.palette_colors [ 0 ] [ index++ ] = static_cast < uint16_t > ( value );

				while ( ( 1 << need ) < range )
					need++;

				bits = base::least ( bits, need );
			}

			av1_sort_colors ( b.palette_colors [ 0 ], b.palette_y );
		}
	}

	if ( b.has_chroma && b.uv_mode == av1_dc_pred ) {
		if ( av1_read ( decoder, lane, lane.cdfs.palette_uv_mode [ b.palette_y > 0 ? 1 : 0 ], 2 ) ) {
			b.palette_uv = av1_read ( decoder, lane, lane.cdfs.palette_uv_size [ size_context ], 7 ) + 2;

			int32_t cached = av1_palette_cache ( decoder, lane, 1, cache );
			int32_t index = 0;

			for ( int32_t i = 0; i < cached && index < b.palette_uv; i++ )
				if ( av1_literal ( lane.symbols, 1 ) )
					b.palette_colors [ 1 ] [ index++ ] = cache [ i ];

			if ( index < b.palette_uv )
				b.palette_colors [ 1 ] [ index++ ] = static_cast < uint16_t > ( av1_literal ( lane.symbols, depth ) );

			int32_t bits = 0;

			if ( index < b.palette_uv )
				bits = depth - 3 + av1_literal ( lane.symbols, 2 );

			while ( index < b.palette_uv ) {
				int32_t delta = av1_literal ( lane.symbols, bits );
				int32_t value = base::clamp ( b.palette_colors [ 1 ] [ index - 1 ] + delta, 0, high );
				int32_t range = ( 1 << depth ) - value;
				int32_t need = 0;

				b.palette_colors [ 1 ] [ index++ ] = static_cast < uint16_t > ( value );

				while ( ( 1 << need ) < range )
					need++;

				bits = base::least ( bits, need );
			}

			av1_sort_colors ( b.palette_colors [ 1 ], b.palette_uv );

			if ( av1_literal ( lane.symbols, 1 ) ) {
				int32_t top = 1 << depth;
				int32_t delta_bits = depth - 4 + av1_literal ( lane.symbols, 2 );

				b.palette_colors [ 2 ] [ 0 ] = static_cast < uint16_t > ( av1_literal ( lane.symbols, depth ) );

				for ( int32_t i = 1; i < b.palette_uv; i++ ) {
					int32_t delta = av1_literal ( lane.symbols, delta_bits );

					if ( delta && av1_literal ( lane.symbols, 1 ) )
						delta = -delta;

					int32_t value = b.palette_colors [ 2 ] [ i - 1 ] + delta;

					if ( value < 0 )
						value += top;

					if ( value >= top )
						value -= top;

					b.palette_colors [ 2 ] [ i ] = static_cast < uint16_t > ( base::clamp ( value, 0, high ) );
				}
			} else {
				for ( int32_t i = 0; i < b.palette_uv; i++ )
					b.palette_colors [ 2 ] [ i ] = static_cast < uint16_t > ( av1_literal ( lane.symbols, depth ) );
			}
		}
	}
}

void media::av1_filter_intra_info ( av1_decoder& decoder, av1_lane& lane ) {
	av1_block& b = lane.block;

	b.filter_intra = false;

	if ( decoder.sequence.filter_intra && b.y_mode == av1_dc_pred && b.palette_y == 0 && base::most ( av1_block_wide [ b.size ], av1_block_high [ b.size ] ) <= 32 ) {
		b.filter_intra = av1_read ( decoder, lane, lane.cdfs.filter_intra [ b.size ], 2 ) != 0;

		if ( b.filter_intra )
			b.filter_intra_mode = av1_read ( decoder, lane, lane.cdfs.filter_intra_mode, 5 );
	}
}

void media::av1_intra_frame_info ( av1_decoder& decoder, av1_lane& lane ) {
	const av1_header& header = decoder.header;
	av1_block& b = lane.block;

	b.skip = false;

	if ( header.segments.pre_skip ) {
		if ( header.segments.enabled )
			av1_read_segment_id ( decoder, lane );
		else
			b.segment = 0;
	}

	b.skip_mode = false;
	av1_read_skip ( decoder, lane );

	if ( !header.segments.pre_skip ) {
		if ( header.segments.enabled )
			av1_read_segment_id ( decoder, lane );
		else
			b.segment = 0;
	}

	b.lossless = header.lossless [ b.segment ];
	av1_read_cdef ( decoder, lane );
	av1_read_delta_q ( decoder, lane );
	av1_read_delta_lf ( decoder, lane );
	lane.read_deltas = false;
	b.ref [ 0 ] = 0;
	b.ref [ 1 ] = -1;
	b.intrabc = header.allow_intrabc ? av1_read ( decoder, lane, lane.cdfs.intrabc, 2 ) != 0 : false;
	b.palette_y = 0;
	b.palette_uv = 0;
	b.filter_intra = false;
	b.interintra = false;
	b.compound_type = av1_compound_average;
	b.motion_mode = av1_simple;

	if ( b.intrabc ) {
		b.is_inter = true;
		b.interp [ 0 ] = 3;
		b.interp [ 1 ] = 3;
		b.y_mode = av1_dc_pred;
		b.uv_mode = av1_dc_pred;
		av1_find_mv_stack ( decoder, lane, false );
		av1_assign_mv ( decoder, lane, false );

		return;
	}

	b.is_inter = false;

	int32_t above = av1_intra_mode_context [ b.avail_u ? av1_mi_at ( decoder, b.row - 1, b.col ).y_mode : 0 ];
	int32_t left = av1_intra_mode_context [ b.avail_l ? av1_mi_at ( decoder, b.row, b.col - 1 ).y_mode : 0 ];

	b.y_mode = av1_read ( decoder, lane, lane.cdfs.kf_y_mode [ above ] [ left ], 13 );
	b.angle_y = 0;

	if ( b.size >= av1_block_8x8 && b.y_mode >= av1_v_pred && b.y_mode <= av1_d67_pred )
		b.angle_y = av1_read ( decoder, lane, lane.cdfs.angle_delta [ b.y_mode - av1_v_pred ], 7 ) - 3;

	if ( b.has_chroma )
		av1_read_uv ( decoder, lane );
	else
		b.uv_mode = av1_dc_pred;

	if ( b.size >= av1_block_8x8 && av1_block_wide [ b.size ] <= 64 && av1_block_high [ b.size ] <= 64 && header.screen_tools )
		av1_palette_mode_info ( decoder, lane );

	av1_filter_intra_info ( decoder, lane );
}

int32_t media::av1_predicted_segment ( const av1_decoder& decoder, const av1_lane& lane ) {
	const av1_block& b = lane.block;
	int32_t cols = decoder.header.mi_cols;
	int32_t rows = decoder.header.mi_rows;
	int32_t segment = 7;

	if ( decoder.prev_segments.empty ( ) )
		return 0;

	for ( int32_t y = 0; y < b.h4 && b.row + y < rows; y++ )
		for ( int32_t x = 0; x < b.w4 && b.col + x < cols; x++ )
			segment = base::least ( segment, static_cast < int32_t > ( decoder.prev_segments [ ( b.row + y ) * cols + b.col + x ] ) );

	return segment;
}

void media::av1_inter_segment_id ( av1_decoder& decoder, av1_lane& lane, bool pre_skip ) {
	const av1_header& header = decoder.header;
	av1_block& b = lane.block;

	if ( !header.segments.enabled ) {
		b.segment = 0;

		return;
	}

	int32_t predicted = av1_predicted_segment ( decoder, lane );

	if ( !header.segments.update_map ) {
		b.segment = predicted;

		return;
	}

	if ( pre_skip && !header.segments.pre_skip ) {
		b.segment = 0;

		return;
	}

	if ( !pre_skip && b.skip ) {
		for ( int32_t i = 0; i < b.w4; i++ )
			if ( b.col + i < decoder.header.mi_cols )
				lane.above_seg_pred [ b.col + i ] = 0;

		for ( int32_t i = 0; i < b.h4; i++ )
			if ( b.row + i < decoder.header.mi_rows )
				lane.left_seg_pred [ b.row + i ] = 0;

		av1_read_segment_id ( decoder, lane );

		return;
	}

	if ( header.segments.temporal ) {
		int32_t context = lane.left_seg_pred [ b.row ] + lane.above_seg_pred [ b.col ];
		int32_t flag = av1_read ( decoder, lane, lane.cdfs.segment_pred [ context ], 2 );

		if ( flag )
			b.segment = predicted;
		else
			av1_read_segment_id ( decoder, lane );

		for ( int32_t i = 0; i < b.w4; i++ )
			if ( b.col + i < decoder.header.mi_cols )
				lane.above_seg_pred [ b.col + i ] = static_cast < uint8_t > ( flag );

		for ( int32_t i = 0; i < b.h4; i++ )
			if ( b.row + i < decoder.header.mi_rows )
				lane.left_seg_pred [ b.row + i ] = static_cast < uint8_t > ( flag );
	} else {
		av1_read_segment_id ( decoder, lane );
	}
}

void media::av1_count_refs ( av1_decoder& decoder, av1_lane& lane, int32_t* counts ) {
	av1_block& b = lane.block;

	for ( int32_t i = 0; i < 8; i++ )
		counts [ i ] = 0;

	if ( b.avail_u ) {
		const av1_mi& above = av1_mi_at ( decoder, b.row - 1, b.col );

		if ( above.is_inter ) {
			counts [ above.ref [ 0 ] ]++;

			if ( above.ref [ 1 ] > 0 )
				counts [ above.ref [ 1 ] ]++;
		}
	}

	if ( b.avail_l ) {
		const av1_mi& left = av1_mi_at ( decoder, b.row, b.col - 1 );

		if ( left.is_inter ) {
			counts [ left.ref [ 0 ] ]++;

			if ( left.ref [ 1 ] > 0 )
				counts [ left.ref [ 1 ] ]++;
		}
	}
}

int32_t media::av1_vote ( int32_t a, int32_t b ) {
	return a == b ? 1 : a < b ? 0 : 2;
}

int32_t media::av1_comp_mode_context ( av1_decoder& decoder, av1_lane& lane ) {
	av1_block& b = lane.block;
	const av1_mi* above = b.avail_u ? &av1_mi_at ( decoder, b.row - 1, b.col ) : nullptr;
	const av1_mi* left = b.avail_l ? &av1_mi_at ( decoder, b.row, b.col - 1 ) : nullptr;

	if ( above && left ) {
		bool above_single = above->ref [ 1 ] <= 0;
		bool left_single = left->ref [ 1 ] <= 0;
		bool above_backward = above->ref [ 0 ] >= av1_bwdref;
		bool left_backward = left->ref [ 0 ] >= av1_bwdref;

		if ( above_single && left_single )
			return above_backward ^ left_backward ? 1 : 0;

		if ( above_single )
			return 2 + ( above_backward || !above->is_inter ? 1 : 0 );

		if ( left_single )
			return 2 + ( left_backward || !left->is_inter ? 1 : 0 );

		return 4;
	}

	if ( above || left ) {
		const av1_mi* edge = above ? above : left;

		if ( edge->ref [ 1 ] <= 0 )
			return edge->ref [ 0 ] >= av1_bwdref ? 1 : 0;

		return 3;
	}

	return 1;
}

int32_t media::av1_comp_ref_type_context ( av1_decoder& decoder, av1_lane& lane ) {
	av1_block& b = lane.block;
	const av1_mi* above = b.avail_u ? &av1_mi_at ( decoder, b.row - 1, b.col ) : nullptr;
	const av1_mi* left = b.avail_l ? &av1_mi_at ( decoder, b.row, b.col - 1 ) : nullptr;

	if ( above && left ) {
		bool above_intra = !above->is_inter;
		bool left_intra = !left->is_inter;

		if ( above_intra && left_intra )
			return 2;

		if ( above_intra || left_intra ) {
			const av1_mi* inter = above_intra ? left : above;

			if ( inter->ref [ 1 ] <= 0 )
				return 2;

			bool uni = ( inter->ref [ 0 ] >= av1_bwdref ) == ( inter->ref [ 1 ] >= av1_bwdref );

			return 1 + 2 * ( uni ? 1 : 0 );
		}

		bool above_single = above->ref [ 1 ] <= 0;
		bool left_single = left->ref [ 1 ] <= 0;
		int32_t frfa = above->ref [ 0 ];
		int32_t frfl = left->ref [ 0 ];

		if ( above_single && left_single )
			return 1 + 2 * ( !( ( frfa >= av1_bwdref ) ^ ( frfl >= av1_bwdref ) ) ? 1 : 0 );

		if ( above_single || left_single ) {
			const av1_mi* comp = above_single ? left : above;
			bool uni = ( comp->ref [ 0 ] >= av1_bwdref ) == ( comp->ref [ 1 ] >= av1_bwdref );

			if ( !uni )
				return 1;

			return 3 + ( !( ( frfa >= av1_bwdref ) ^ ( frfl >= av1_bwdref ) ) ? 1 : 0 );
		}

		bool above_uni = ( above->ref [ 0 ] >= av1_bwdref ) == ( above->ref [ 1 ] >= av1_bwdref );
		bool left_uni = ( left->ref [ 0 ] >= av1_bwdref ) == ( left->ref [ 1 ] >= av1_bwdref );

		if ( !above_uni && !left_uni )
			return 0;

		if ( !above_uni || !left_uni )
			return 2;

		return 3 + ( !( ( frfa == av1_bwdref ) ^ ( frfl == av1_bwdref ) ) ? 1 : 0 );
	}

	if ( above || left ) {
		const av1_mi* edge = above ? above : left;

		if ( !edge->is_inter )
			return 2;

		if ( edge->ref [ 1 ] <= 0 )
			return 2;

		bool uni = ( edge->ref [ 0 ] >= av1_bwdref ) == ( edge->ref [ 1 ] >= av1_bwdref );

		return 4 * ( uni ? 1 : 0 );
	}

	return 2;
}

void media::av1_read_ref_frames ( av1_decoder& decoder, av1_lane& lane ) {
	const av1_header& header = decoder.header;
	av1_block& b = lane.block;
	av1_cdfs& cdfs = lane.cdfs;

	if ( b.skip_mode ) {
		b.ref [ 0 ] = header.skip_frames [ 0 ];
		b.ref [ 1 ] = header.skip_frames [ 1 ];

		return;
	}

	if ( av1_feature ( decoder, b.segment, 5 ) ) {
		b.ref [ 0 ] = header.segments.data [ b.segment ] [ 5 ];
		b.ref [ 1 ] = -1;

		return;
	}

	if ( av1_feature ( decoder, b.segment, 6 ) || av1_feature ( decoder, b.segment, 7 ) ) {
		b.ref [ 0 ] = av1_last;
		b.ref [ 1 ] = -1;

		return;
	}

	int32_t counts [ 8 ] = { };

	av1_count_refs ( decoder, lane, counts );

	int32_t forward = counts [ 1 ] + counts [ 2 ] + counts [ 3 ] + counts [ 4 ];
	int32_t backward = counts [ 5 ] + counts [ 6 ] + counts [ 7 ];
	int32_t ll2 = av1_vote ( counts [ 1 ] + counts [ 2 ], counts [ 3 ] + counts [ 4 ] );
	int32_t l_l2 = av1_vote ( counts [ 1 ], counts [ 2 ] );
	int32_t l3_g = av1_vote ( counts [ 3 ], counts [ 4 ] );
	int32_t brf_arf = av1_vote ( counts [ 5 ] + counts [ 6 ], counts [ 7 ] );
	int32_t brf_arf2 = av1_vote ( counts [ 5 ], counts [ 6 ] );
	bool compound = false;

	if ( header.reference_select && base::least ( b.w4, b.h4 ) >= 2 )
		compound = av1_read ( decoder, lane, cdfs.comp_inter [ av1_comp_mode_context ( decoder, lane ) ], 2 ) != 0;

	if ( compound ) {
		bool bidirectional = av1_read ( decoder, lane, cdfs.comp_ref_type [ av1_comp_ref_type_context ( decoder, lane ) ], 2 ) != 0;

		if ( !bidirectional ) {
			if ( av1_read ( decoder, lane, cdfs.uni_comp_ref [ av1_vote ( forward, backward ) ] [ 0 ], 2 ) ) {
				b.ref [ 0 ] = av1_bwdref;
				b.ref [ 1 ] = av1_altref;
			} else {
				int32_t p1 = av1_vote ( counts [ 2 ], counts [ 3 ] + counts [ 4 ] );

				if ( av1_read ( decoder, lane, cdfs.uni_comp_ref [ p1 ] [ 1 ], 2 ) ) {
					b.ref [ 0 ] = av1_last;
					b.ref [ 1 ] = av1_read ( decoder, lane, cdfs.uni_comp_ref [ l3_g ] [ 2 ], 2 ) ? av1_golden : 3;
				} else {
					b.ref [ 0 ] = av1_last;
					b.ref [ 1 ] = 2;
				}
			}
		} else {
			if ( !av1_read ( decoder, lane, cdfs.comp_ref [ ll2 ] [ 0 ], 2 ) )
				b.ref [ 0 ] = av1_read ( decoder, lane, cdfs.comp_ref [ l_l2 ] [ 1 ], 2 ) ? 2 : av1_last;
			else
				b.ref [ 0 ] = av1_read ( decoder, lane, cdfs.comp_ref [ l3_g ] [ 2 ], 2 ) ? av1_golden : 3;

			if ( !av1_read ( decoder, lane, cdfs.comp_bwdref [ brf_arf ] [ 0 ], 2 ) )
				b.ref [ 1 ] = av1_read ( decoder, lane, cdfs.comp_bwdref [ brf_arf2 ] [ 1 ], 2 ) ? av1_altref2 : av1_bwdref;
			else
				b.ref [ 1 ] = av1_altref;
		}

		return;
	}

	if ( av1_read ( decoder, lane, cdfs.single_ref [ av1_vote ( forward, backward ) ] [ 0 ], 2 ) ) {
		if ( !av1_read ( decoder, lane, cdfs.single_ref [ brf_arf ] [ 1 ], 2 ) )
			b.ref [ 0 ] = av1_read ( decoder, lane, cdfs.single_ref [ brf_arf2 ] [ 5 ], 2 ) ? av1_altref2 : av1_bwdref;
		else
			b.ref [ 0 ] = av1_altref;
	} else {
		if ( av1_read ( decoder, lane, cdfs.single_ref [ ll2 ] [ 2 ], 2 ) )
			b.ref [ 0 ] = av1_read ( decoder, lane, cdfs.single_ref [ l3_g ] [ 4 ], 2 ) ? av1_golden : 3;
		else
			b.ref [ 0 ] = av1_read ( decoder, lane, cdfs.single_ref [ l_l2 ] [ 3 ], 2 ) ? 2 : av1_last;
	}

	b.ref [ 1 ] = -1;
}

bool media::av1_has_nearmv ( int32_t mode ) {
	return mode == av1_near_mv || mode == av1_near_near || mode == av1_near_new || mode == av1_new_near;
}

void media::av1_read_drl ( av1_decoder& decoder, av1_lane& lane ) {
	av1_block& b = lane.block;

	b.ref_mv_idx = 0;

	if ( b.y_mode == av1_new_mv || b.y_mode == av1_new_new ) {
		for ( int32_t idx = 0; idx < 2; idx++ ) {
			if ( b.num_mv_found > idx + 1 ) {
				int32_t bit = av1_read ( decoder, lane, lane.cdfs.drl [ b.drl_ctx [ idx ] ], 2 );

				if ( bit == 0 ) {
					b.ref_mv_idx = idx;

					break;
				}

				b.ref_mv_idx = idx + 1;
			}
		}
	} else if ( av1_has_nearmv ( b.y_mode ) ) {
		b.ref_mv_idx = 1;

		for ( int32_t idx = 1; idx < 3; idx++ ) {
			if ( b.num_mv_found > idx + 1 ) {
				int32_t bit = av1_read ( decoder, lane, lane.cdfs.drl [ b.drl_ctx [ idx ] ], 2 );

				if ( bit == 0 ) {
					b.ref_mv_idx = idx;

					break;
				}

				b.ref_mv_idx = idx + 1;
			}
		}
	}
}

void media::av1_read_interintra ( av1_decoder& decoder, av1_lane& lane, bool compound ) {
	av1_block& b = lane.block;

	b.interintra = false;

	if ( !b.skip_mode && decoder.sequence.interintra && !compound && b.size >= av1_block_8x8 && b.size <= av1_block_32x32 ) {
		int32_t group = av1_size_group [ b.size ];

		b.interintra = av1_read ( decoder, lane, lane.cdfs.interintra [ group ], 2 ) != 0;

		if ( b.interintra ) {
			b.interintra_mode = av1_read ( decoder, lane, lane.cdfs.interintra_mode [ group ], 4 );
			b.ref [ 1 ] = 0;
			b.angle_y = 0;
			b.angle_uv = 0;
			b.filter_intra = false;
			b.wedge_interintra = av1_wedge_bits [ b.size ] > 0 ? av1_read ( decoder, lane, lane.cdfs.wedge_interintra [ b.size ], 2 ) != 0 : false;

			if ( b.wedge_interintra ) {
				b.wedge_index = av1_read ( decoder, lane, lane.cdfs.wedge_index [ b.size ], 16 );
				b.wedge_sign = 0;
			}
		}
	}
}

void media::av1_read_motion_mode ( av1_decoder& decoder, av1_lane& lane, bool compound ) {
	const av1_header& header = decoder.header;
	av1_block& b = lane.block;

	b.motion_mode = av1_simple;

	if ( b.skip_mode || !header.motion_switchable )
		return;

	if ( base::least ( av1_block_wide [ b.size ], av1_block_high [ b.size ] ) < 8 )
		return;

	if ( !header.integer_mv && ( b.y_mode == av1_global_mv || b.y_mode == av1_global_global ) && header.gm_type [ b.ref [ 0 ] ] > av1_translation )
		return;

	if ( compound || b.ref [ 1 ] == 0 || !av1_overlappable ( decoder, lane ) )
		return;

	av1_find_warp_samples ( decoder, lane );

	if ( header.integer_mv || b.num_samples == 0 || !header.allow_warped || av1_scaled ( decoder, b.ref [ 0 ] ) ) {
		b.motion_mode = av1_read ( decoder, lane, lane.cdfs.obmc [ b.size ], 2 ) ? av1_obmc : av1_simple;

		return;
	}

	b.motion_mode = av1_read ( decoder, lane, lane.cdfs.motion_mode [ b.size ], 3 );
}

void media::av1_read_compound_type ( av1_decoder& decoder, av1_lane& lane, bool compound ) {
	const av1_sequence& sequence = decoder.sequence;
	av1_block& b = lane.block;

	b.comp_group = 0;
	b.compound_idx = 1;
	b.compound_type = av1_compound_average;

	if ( b.skip_mode )
		return;

	if ( !compound ) {
		if ( b.interintra )
			b.compound_type = b.wedge_interintra ? av1_compound_wedge : av1_compound_intra;

		return;
	}

	const av1_mi* above = b.avail_u ? &av1_mi_at ( decoder, b.row - 1, b.col ) : nullptr;
	const av1_mi* left = b.avail_l ? &av1_mi_at ( decoder, b.row, b.col - 1 ) : nullptr;
	int32_t wedge = av1_wedge_bits [ b.size ];

	if ( sequence.masked_compound ) {
		int32_t above_ctx = 0;
		int32_t left_ctx = 0;

		if ( above )
			above_ctx = above->ref [ 1 ] > 0 ? above->comp_group : above->ref [ 0 ] == av1_altref ? 3 : 0;

		if ( left )
			left_ctx = left->ref [ 1 ] > 0 ? left->comp_group : left->ref [ 0 ] == av1_altref ? 3 : 0;

		b.comp_group = av1_read ( decoder, lane, lane.cdfs.comp_group [ base::least ( 5, above_ctx + left_ctx ) ], 2 );
	}

	if ( b.comp_group == 0 ) {
		if ( sequence.jnt_comp ) {
			int32_t current = decoder.header.order_hint;
			int32_t backward_hint = decoder.header.order_hints [ b.ref [ 0 ] ];
			int32_t forward_hint = decoder.header.order_hints [ b.ref [ 1 ] ];
			int32_t fwd = av1_relative_distance ( decoder, forward_hint, current );
			int32_t bck = av1_relative_distance ( decoder, current, backward_hint );
			int32_t offset = ( fwd < 0 ? -fwd : fwd ) == ( bck < 0 ? -bck : bck ) ? 1 : 0;
			int32_t above_ctx = 0;
			int32_t left_ctx = 0;

			if ( above )
				above_ctx = above->ref [ 1 ] > 0 ? above->compound_idx : above->ref [ 0 ] == av1_altref ? 1 : 0;

			if ( left )
				left_ctx = left->ref [ 1 ] > 0 ? left->compound_idx : left->ref [ 0 ] == av1_altref ? 1 : 0;

			b.compound_idx = av1_read ( decoder, lane, lane.cdfs.compound_idx [ above_ctx + left_ctx + 3 * offset ], 2 );
			b.compound_type = b.compound_idx ? av1_compound_average : av1_compound_distance;
		}
	} else {
		b.compound_type = wedge == 0 ? av1_compound_diffwtd : av1_read ( decoder, lane, lane.cdfs.compound_type [ b.size ], 2 );
	}

	if ( b.compound_type == av1_compound_wedge ) {
		b.wedge_index = av1_read ( decoder, lane, lane.cdfs.wedge_index [ b.size ], 16 );
		b.wedge_sign = av1_literal ( lane.symbols, 1 );
	} else if ( b.compound_type == av1_compound_diffwtd ) {
		b.mask_type = av1_literal ( lane.symbols, 1 );
	}
}

bool media::av1_needs_interp ( const av1_decoder& decoder, const av1_lane& lane ) {
	const av1_block& b = lane.block;
	const av1_header& header = decoder.header;
	bool large = base::least ( av1_block_wide [ b.size ], av1_block_high [ b.size ] ) >= 8;

	if ( b.skip_mode || b.motion_mode == av1_local_warp )
		return false;

	if ( large && b.y_mode == av1_global_mv )
		return header.gm_type [ b.ref [ 0 ] ] == av1_translation;

	if ( large && b.y_mode == av1_global_global )
		return header.gm_type [ b.ref [ 0 ] ] == av1_translation || header.gm_type [ b.ref [ 1 ] ] == av1_translation;

	return true;
}

int32_t media::av1_interp_context ( av1_decoder& decoder, av1_lane& lane, int32_t direction ) {
	av1_block& b = lane.block;
	int32_t context = ( ( direction & 1 ) * 2 + ( b.ref [ 1 ] > 0 ? 1 : 0 ) ) * 4;
	int32_t left_type = 3;
	int32_t above_type = 3;

	if ( b.avail_l ) {
		const av1_mi& left = av1_mi_at ( decoder, b.row, b.col - 1 );

		if ( left.ref [ 0 ] == b.ref [ 0 ] || left.ref [ 1 ] == b.ref [ 0 ] )
			left_type = left.interp [ direction ];
	}

	if ( b.avail_u ) {
		const av1_mi& above = av1_mi_at ( decoder, b.row - 1, b.col );

		if ( above.ref [ 0 ] == b.ref [ 0 ] || above.ref [ 1 ] == b.ref [ 0 ] )
			above_type = above.interp [ direction ];
	}

	if ( left_type == above_type )
		context += left_type;
	else if ( left_type == 3 )
		context += above_type;
	else if ( above_type == 3 )
		context += left_type;
	else
		context += 3;

	return context;
}

void media::av1_inter_block_info ( av1_decoder& decoder, av1_lane& lane ) {
	const av1_header& header = decoder.header;
	av1_block& b = lane.block;

	b.palette_y = 0;
	b.palette_uv = 0;
	b.filter_intra = false;
	av1_read_ref_frames ( decoder, lane );

	bool compound = b.ref [ 1 ] > 0;

	av1_find_mv_stack ( decoder, lane, compound );

	if ( b.skip_mode ) {
		b.y_mode = av1_nearest_nearest;
	} else if ( av1_feature ( decoder, b.segment, 6 ) || av1_feature ( decoder, b.segment, 7 ) ) {
		b.y_mode = av1_global_mv;
	} else if ( compound ) {
		int32_t context = av1_compound_mode_ctx [ b.ref_mv_ctx >> 1 ] [ base::least ( b.new_mv_ctx, 4 ) ];

		b.y_mode = av1_nearest_nearest + av1_read ( decoder, lane, lane.cdfs.compound_mode [ context ], 8 );
	} else if ( av1_read ( decoder, lane, lane.cdfs.newmv [ b.new_mv_ctx ], 2 ) == 0 ) {
		b.y_mode = av1_new_mv;
	} else if ( av1_read ( decoder, lane, lane.cdfs.zeromv [ b.zero_mv_ctx ], 2 ) == 0 ) {
		b.y_mode = av1_global_mv;
	} else {
		b.y_mode = av1_read ( decoder, lane, lane.cdfs.refmv [ b.ref_mv_ctx ], 2 ) == 0 ? av1_nearest_mv : av1_near_mv;
	}

	av1_read_drl ( decoder, lane );
	av1_assign_mv ( decoder, lane, compound );
	av1_read_interintra ( decoder, lane, compound );
	av1_read_motion_mode ( decoder, lane, compound );
	av1_read_compound_type ( decoder, lane, compound );

	if ( header.interp == 4 ) {
		int32_t directions = decoder.sequence.dual_filter ? 2 : 1;

		for ( int32_t direction = 0; direction < directions; direction++ ) {
			if ( av1_needs_interp ( decoder, lane ) )
				b.interp [ direction ] = av1_read ( decoder, lane, lane.cdfs.interp [ av1_interp_context ( decoder, lane, direction ) ], 3 );
			else
				b.interp [ direction ] = 0;
		}

		if ( !decoder.sequence.dual_filter )
			b.interp [ 1 ] = b.interp [ 0 ];
	} else {
		b.interp [ 0 ] = header.interp;
		b.interp [ 1 ] = header.interp;
	}
}

void media::av1_intra_block_info ( av1_decoder& decoder, av1_lane& lane ) {
	const av1_header& header = decoder.header;
	av1_block& b = lane.block;

	b.ref [ 0 ] = 0;
	b.ref [ 1 ] = -1;
	b.y_mode = av1_read ( decoder, lane, lane.cdfs.y_mode [ av1_size_group [ b.size ] ], 13 );
	b.angle_y = 0;

	if ( b.size >= av1_block_8x8 && b.y_mode >= av1_v_pred && b.y_mode <= av1_d67_pred )
		b.angle_y = av1_read ( decoder, lane, lane.cdfs.angle_delta [ b.y_mode - av1_v_pred ], 7 ) - 3;

	if ( b.has_chroma )
		av1_read_uv ( decoder, lane );
	else
		b.uv_mode = av1_dc_pred;

	b.palette_y = 0;
	b.palette_uv = 0;

	if ( b.size >= av1_block_8x8 && av1_block_wide [ b.size ] <= 64 && av1_block_high [ b.size ] <= 64 && header.screen_tools )
		av1_palette_mode_info ( decoder, lane );

	av1_filter_intra_info ( decoder, lane );
}

void media::av1_inter_frame_info ( av1_decoder& decoder, av1_lane& lane ) {
	const av1_header& header = decoder.header;
	av1_block& b = lane.block;

	b.intrabc = false;
	b.skip = false;
	b.interintra = false;
	b.motion_mode = av1_simple;
	b.compound_type = av1_compound_average;
	av1_inter_segment_id ( decoder, lane, true );

	bool skip_allowed = !( av1_feature ( decoder, b.segment, 6 ) || av1_feature ( decoder, b.segment, 5 ) || av1_feature ( decoder, b.segment, 7 ) || !header.skip_mode || av1_block_wide [ b.size ] < 8 || av1_block_high [ b.size ] < 8 );

	b.skip_mode = false;

	if ( skip_allowed ) {
		int32_t context = 0;

		if ( b.avail_u )
			context += av1_mi_at ( decoder, b.row - 1, b.col ).skip_mode;

		if ( b.avail_l )
			context += av1_mi_at ( decoder, b.row, b.col - 1 ).skip_mode;

		b.skip_mode = av1_read ( decoder, lane, lane.cdfs.skip_mode [ context ], 2 ) != 0;
	}

	if ( b.skip_mode )
		b.skip = true;
	else
		av1_read_skip ( decoder, lane );

	if ( !header.segments.pre_skip )
		av1_inter_segment_id ( decoder, lane, false );

	b.lossless = header.lossless [ b.segment ];
	av1_read_cdef ( decoder, lane );
	av1_read_delta_q ( decoder, lane );
	av1_read_delta_lf ( decoder, lane );
	lane.read_deltas = false;

	if ( b.skip_mode ) {
		b.is_inter = true;
	} else if ( av1_feature ( decoder, b.segment, 5 ) ) {
		b.is_inter = header.segments.data [ b.segment ] [ 5 ] != 0;
	} else if ( av1_feature ( decoder, b.segment, 7 ) ) {
		b.is_inter = true;
	} else {
		int32_t context = 0;
		bool above_intra = b.avail_u && !av1_mi_at ( decoder, b.row - 1, b.col ).is_inter;
		bool left_intra = b.avail_l && !av1_mi_at ( decoder, b.row, b.col - 1 ).is_inter;

		if ( b.avail_u && b.avail_l )
			context = left_intra && above_intra ? 3 : ( left_intra || above_intra ? 1 : 0 );
		else if ( b.avail_u || b.avail_l )
			context = 2 * ( ( b.avail_u ? above_intra : left_intra ) ? 1 : 0 );

		b.is_inter = av1_read ( decoder, lane, lane.cdfs.intra_inter [ context ], 2 ) != 0;
	}

	if ( b.is_inter )
		av1_inter_block_info ( decoder, lane );
	else
		av1_intra_block_info ( decoder, lane );
}