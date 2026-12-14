#include "media/video/av1/av1_mvs/av1_mvs.h"
#include "media/video/av1/av1_modes/av1_modes.h"
#include "media/video/av1/av1_lookup/av1_lookup.h"
#include "media/video/av1/av1_obu/av1_obu.h"
#include "media/video/av1/av1_tables/av1_tables.h"
#include "base/math/math.h"

void media::av1_lower_precision ( int32_t* mv, bool high_precision, bool integer ) {
	for ( int32_t i = 0; i < 2; i++ ) {
		if ( integer ) {
			int32_t mod = mv [ i ] % 8;

			if ( mod != 0 ) {
				mv [ i ] -= mod;

				if ( ( mod < 0 ? -mod : mod ) > 4 )
					mv [ i ] += mod > 0 ? 8 : -8;
			}
		} else if ( !high_precision && ( mv [ i ] & 1 ) ) {
			mv [ i ] += mv [ i ] > 0 ? -1 : 1;
		}
	}
}

void media::av1_global_vector ( const av1_decoder& decoder, const av1_lane& lane, int32_t ref, int32_t* mv ) {
	const av1_header& header = decoder.header;
	const av1_block& b = lane.block;

	mv [ 0 ] = 0;
	mv [ 1 ] = 0;

	if ( ref <= 0 || header.gm_type [ ref ] == av1_identity )
		return;

	const int32_t* m = header.gm_params [ ref ];

	if ( header.gm_type [ ref ] == av1_translation ) {
		mv [ 0 ] = m [ 0 ] >> 13;
		mv [ 1 ] = m [ 1 ] >> 13;

		if ( header.integer_mv )
			av1_lower_precision ( mv, true, true );

		return;
	}

	int32_t x = b.col * 4 + av1_block_wide [ b.size ] / 2 - 1;
	int32_t y = b.row * 4 + av1_block_high [ b.size ] / 2 - 1;
	int32_t xc = ( m [ 2 ] - ( 1 << av1_warp_bits ) ) * x + m [ 3 ] * y + m [ 0 ];
	int32_t yc = m [ 4 ] * x + ( m [ 5 ] - ( 1 << av1_warp_bits ) ) * y + m [ 1 ];
	int32_t values [ 2 ] = { yc, xc };

	for ( int32_t i = 0; i < 2; i++ ) {
		int32_t v = values [ i ];

		if ( header.high_precision_mv )
			mv [ i ] = v < 0 ? -( ( -v + ( 1 << 12 ) ) >> 13 ) : ( v + ( 1 << 12 ) ) >> 13;
		else
			mv [ i ] = ( v < 0 ? -( ( -v + ( 1 << 13 ) ) >> 14 ) : ( v + ( 1 << 13 ) ) >> 14 ) * 2;
	}

	if ( header.integer_mv )
		av1_lower_precision ( mv, true, true );
}

bool media::av1_top_right ( const av1_decoder& decoder, const av1_lane& lane ) {
	const av1_block& b = lane.block;
	int32_t superblock = decoder.sequence.use_128 ? 32 : 16;
	int32_t mask_row = b.row & ( superblock - 1 );
	int32_t mask_col = b.col & ( superblock - 1 );
	int32_t bs = base::most ( b.w4, b.h4 );

	if ( bs > 16 )
		return false;

	bool has = !( ( mask_row & bs ) && ( mask_col & bs ) );

	while ( bs < superblock ) {
		if ( !( mask_col & bs ) )
			break;

		if ( ( mask_col & ( 2 * bs ) ) && ( mask_row & ( 2 * bs ) ) ) {
			has = false;

			break;
		}

		bs <<= 1;
	}

	if ( b.w4 < b.h4 && !b.last_vertical )
		has = true;

	if ( b.w4 > b.h4 && !b.first_horizontal )
		has = false;

	if ( b.partition == av1_partition_vert_a && b.w4 == b.h4 && ( mask_row & bs ) )
		has = false;

	return has;
}

bool media::av1_global_block ( const av1_decoder& decoder, const av1_mi& candidate, int32_t ref ) {
	int32_t mode = candidate.y_mode;
	bool sized = base::least ( av1_block_wide [ candidate.size ], av1_block_high [ candidate.size ] ) >= 8;

	return ( mode == av1_global_mv || mode == av1_global_global ) && decoder.header.gm_type [ ref ] > av1_translation && sized;
}

void media::av1_add_candidate ( av1_decoder& decoder, av1_lane& lane, const av1_mi& candidate, int32_t weight, int32_t& matches, int32_t& new_mvs ) {
	av1_block& b = lane.block;

	if ( !candidate.is_inter )
		return;

	bool newish = candidate.y_mode == av1_new_mv || candidate.y_mode == av1_new_new || candidate.y_mode == av1_nearest_new || candidate.y_mode == av1_new_nearest || candidate.y_mode == av1_near_new || candidate.y_mode == av1_new_near;

	if ( b.ref [ 1 ] <= 0 ) {
		for ( int32_t k = 0; k < 2; k++ ) {
			if ( candidate.ref [ k ] != b.ref [ 0 ] )
				continue;

			int32_t mv [ 2 ] = { candidate.mv [ k ] [ 0 ], candidate.mv [ k ] [ 1 ] };

			if ( av1_global_block ( decoder, candidate, b.ref [ 0 ] ) ) {
				mv [ 0 ] = b.global_mvs [ 0 ] [ 0 ];
				mv [ 1 ] = b.global_mvs [ 0 ] [ 1 ];
			}

			int32_t index = 0;

			for ( ; index < b.num_mv_found; index++ ) {
				if ( b.stack [ index ].mv [ 0 ] [ 0 ] == mv [ 0 ] && b.stack [ index ].mv [ 0 ] [ 1 ] == mv [ 1 ] ) {
					b.stack [ index ].weight += weight;

					break;
				}
			}

			if ( index == b.num_mv_found && b.num_mv_found < 8 ) {
				b.stack [ index ].mv [ 0 ] [ 0 ] = static_cast < int16_t > ( mv [ 0 ] );
				b.stack [ index ].mv [ 0 ] [ 1 ] = static_cast < int16_t > ( mv [ 1 ] );
				b.stack [ index ].weight = weight;
				b.num_mv_found++;
			}

			if ( newish )
				new_mvs++;

			matches++;
		}

		return;
	}

	if ( candidate.ref [ 0 ] != b.ref [ 0 ] || candidate.ref [ 1 ] != b.ref [ 1 ] )
		return;

	int32_t mvs [ 2 ] [ 2 ] = { };

	for ( int32_t k = 0; k < 2; k++ ) {
		if ( av1_global_block ( decoder, candidate, b.ref [ k ] ) ) {
			mvs [ k ] [ 0 ] = b.global_mvs [ k ] [ 0 ];
			mvs [ k ] [ 1 ] = b.global_mvs [ k ] [ 1 ];
		} else {
			mvs [ k ] [ 0 ] = candidate.mv [ k ] [ 0 ];
			mvs [ k ] [ 1 ] = candidate.mv [ k ] [ 1 ];
		}
	}

	int32_t index = 0;

	for ( ; index < b.num_mv_found; index++ ) {
		const av1_candidate& entry = b.stack [ index ];

		if ( entry.mv [ 0 ] [ 0 ] == mvs [ 0 ] [ 0 ] && entry.mv [ 0 ] [ 1 ] == mvs [ 0 ] [ 1 ] && entry.mv [ 1 ] [ 0 ] == mvs [ 1 ] [ 0 ] && entry.mv [ 1 ] [ 1 ] == mvs [ 1 ] [ 1 ] ) {
			b.stack [ index ].weight += weight;

			break;
		}
	}

	if ( index == b.num_mv_found && b.num_mv_found < 8 ) {
		for ( int32_t k = 0; k < 2; k++ )
			for ( int32_t c = 0; c < 2; c++ )
				b.stack [ index ].mv [ k ] [ c ] = static_cast < int16_t > ( mvs [ k ] [ c ] );

		b.stack [ index ].weight = weight;
		b.num_mv_found++;
	}

	if ( newish )
		new_mvs++;

	matches++;
}

void media::av1_scan_row ( av1_decoder& decoder, av1_lane& lane, int32_t offset, int32_t max_offset, int32_t& processed, int32_t& matches, int32_t& new_mvs ) {
	av1_block& b = lane.block;
	int32_t end = base::least ( base::least ( b.w4, decoder.header.mi_cols - b.col ), 16 );
	int32_t col_offset = 0;
	int32_t magnitude = offset < 0 ? -offset : offset;

	if ( magnitude > 1 ) {
		col_offset = 1;

		if ( ( b.col & 1 ) && b.w4 < 2 )
			col_offset--;
	}

	bool step16 = b.w4 >= 16;

	for ( int32_t i = 0; i < end; ) {
		const av1_mi& candidate = av1_mi_at ( decoder, b.row + offset, b.col + col_offset + i );
		int32_t n4_w = av1_block_wide [ candidate.size ] >> 2;
		int32_t length = base::least ( b.w4, n4_w );

		if ( step16 )
			length = base::most ( 4, length );
		else if ( magnitude > 1 )
			length = base::most ( length, 2 );

		int32_t weight = 2;

		if ( b.w4 >= 2 && b.w4 <= n4_w ) {
			int32_t increment = base::least ( -max_offset + offset + 1, static_cast < int32_t > ( av1_block_high [ candidate.size ] >> 2 ) );

			weight = base::most ( weight, increment );
			processed = increment - offset - 1;
		}

		av1_add_candidate ( decoder, lane, candidate, length * weight, matches, new_mvs );
		i += length;
	}
}

void media::av1_scan_col ( av1_decoder& decoder, av1_lane& lane, int32_t offset, int32_t max_offset, int32_t& processed, int32_t& matches, int32_t& new_mvs ) {
	av1_block& b = lane.block;
	int32_t end = base::least ( base::least ( b.h4, decoder.header.mi_rows - b.row ), 16 );
	int32_t row_offset = 0;
	int32_t magnitude = offset < 0 ? -offset : offset;

	if ( magnitude > 1 ) {
		row_offset = 1;

		if ( ( b.row & 1 ) && b.h4 < 2 )
			row_offset--;
	}

	bool step16 = b.h4 >= 16;

	for ( int32_t i = 0; i < end; ) {
		const av1_mi& candidate = av1_mi_at ( decoder, b.row + row_offset + i, b.col + offset );
		int32_t n4_h = av1_block_high [ candidate.size ] >> 2;
		int32_t length = base::least ( b.h4, n4_h );

		if ( step16 )
			length = base::most ( 4, length );
		else if ( magnitude > 1 )
			length = base::most ( length, 2 );

		int32_t weight = 2;

		if ( b.h4 >= 2 && b.h4 <= n4_h ) {
			int32_t increment = base::least ( -max_offset + offset + 1, static_cast < int32_t > ( av1_block_wide [ candidate.size ] >> 2 ) );

			weight = base::most ( weight, increment );
			processed = increment - offset - 1;
		}

		av1_add_candidate ( decoder, lane, candidate, length * weight, matches, new_mvs );
		i += length;
	}
}

void media::av1_scan_point ( av1_decoder& decoder, av1_lane& lane, int32_t row_offset, int32_t col_offset, int32_t& matches, int32_t& new_mvs ) {
	av1_block& b = lane.block;
	int32_t row = b.row + row_offset;
	int32_t col = b.col + col_offset;

	if ( !av1_inside ( decoder, lane, row, col ) )
		return;

	av1_add_candidate ( decoder, lane, av1_mi_at ( decoder, row, col ), 4, matches, new_mvs );
}

void media::av1_project ( int32_t* out, const int16_t* mv, int32_t numerator, int32_t denominator ) {
	int32_t den = base::least ( denominator, 31 );
	int32_t num = base::clamp ( numerator, -31, 31 );

	for ( int32_t i = 0; i < 2; i++ ) {
		int32_t product = mv [ i ] * num * av1_div_mult [ den ];
		int32_t value = product < 0 ? -( ( -product + ( 1 << 13 ) ) >> 14 ) : ( product + ( 1 << 13 ) ) >> 14;

		out [ i ] = base::clamp ( value, -16383, 16383 );
	}
}

bool media::av1_add_temporal ( av1_decoder& decoder, av1_lane& lane, int32_t row, int32_t col, int32_t& mode_context ) {
	av1_block& b = lane.block;
	const av1_header& header = decoder.header;
	int32_t pos_row = ( b.row & 1 ) ? row : row + 1;
	int32_t pos_col = ( b.col & 1 ) ? col : col + 1;

	if ( !av1_inside ( decoder, lane, b.row + pos_row, b.col + pos_col ) )
		return false;

	int32_t index = ( ( b.row + pos_row ) >> 1 ) * ( header.mi_cols >> 1 ) + ( ( b.col + pos_col ) >> 1 );

	if ( index < 0 || index >= decoder.motion_offset.count ( ) || decoder.motion_offset [ index ] == 0 )
		return false;

	const int16_t* field = decoder.motion_field.data ( ) + index * 2;
	int32_t offset = decoder.motion_offset [ index ];
	int32_t mv0 [ 2 ] = { };
	int32_t distance0 = av1_relative_distance ( decoder, header.order_hint, header.order_hints [ b.ref [ 0 ] ] );

	av1_project ( mv0, field, distance0, offset );
	av1_lower_precision ( mv0, header.high_precision_mv, header.integer_mv );

	if ( b.ref [ 1 ] <= 0 ) {
		if ( row == 0 && col == 0 ) {
			int32_t dy = mv0 [ 0 ] - b.global_mvs [ 0 ] [ 0 ];
			int32_t dx = mv0 [ 1 ] - b.global_mvs [ 0 ] [ 1 ];

			if ( dy >= 16 || dy <= -16 || dx >= 16 || dx <= -16 )
				mode_context |= 1 << 3;
		}

		int32_t i = 0;

		for ( ; i < b.num_mv_found; i++ )
			if ( b.stack [ i ].mv [ 0 ] [ 0 ] == mv0 [ 0 ] && b.stack [ i ].mv [ 0 ] [ 1 ] == mv0 [ 1 ] )
				break;

		if ( i < b.num_mv_found )
			b.stack [ i ].weight += 2;

		if ( i == b.num_mv_found && b.num_mv_found < 8 ) {
			b.stack [ i ].mv [ 0 ] [ 0 ] = static_cast < int16_t > ( mv0 [ 0 ] );
			b.stack [ i ].mv [ 0 ] [ 1 ] = static_cast < int16_t > ( mv0 [ 1 ] );
			b.stack [ i ].weight = 2;
			b.num_mv_found++;
		}

		return true;
	}

	int32_t mv1 [ 2 ] = { };
	int32_t distance1 = av1_relative_distance ( decoder, header.order_hint, header.order_hints [ b.ref [ 1 ] ] );

	av1_project ( mv1, field, distance1, offset );
	av1_lower_precision ( mv1, header.high_precision_mv, header.integer_mv );

	if ( row == 0 && col == 0 ) {
		int32_t d [ 4 ] = { mv0 [ 0 ] - b.global_mvs [ 0 ] [ 0 ], mv0 [ 1 ] - b.global_mvs [ 0 ] [ 1 ], mv1 [ 0 ] - b.global_mvs [ 1 ] [ 0 ], mv1 [ 1 ] - b.global_mvs [ 1 ] [ 1 ] };
		bool far = false;

		for ( int32_t k = 0; k < 4; k++ )
			if ( d [ k ] >= 16 || d [ k ] <= -16 )
				far = true;

		if ( far )
			mode_context |= 1 << 3;
	}

	int32_t i = 0;

	for ( ; i < b.num_mv_found; i++ ) {
		const av1_candidate& entry = b.stack [ i ];

		if ( entry.mv [ 0 ] [ 0 ] == mv0 [ 0 ] && entry.mv [ 0 ] [ 1 ] == mv0 [ 1 ] && entry.mv [ 1 ] [ 0 ] == mv1 [ 0 ] && entry.mv [ 1 ] [ 1 ] == mv1 [ 1 ] )
			break;
	}

	if ( i < b.num_mv_found )
		b.stack [ i ].weight += 2;

	if ( i == b.num_mv_found && b.num_mv_found < 8 ) {
		b.stack [ i ].mv [ 0 ] [ 0 ] = static_cast < int16_t > ( mv0 [ 0 ] );
		b.stack [ i ].mv [ 0 ] [ 1 ] = static_cast < int16_t > ( mv0 [ 1 ] );
		b.stack [ i ].mv [ 1 ] [ 0 ] = static_cast < int16_t > ( mv1 [ 0 ] );
		b.stack [ i ].mv [ 1 ] [ 1 ] = static_cast < int16_t > ( mv1 [ 1 ] );
		b.stack [ i ].weight = 2;
		b.num_mv_found++;
	}

	return true;
}

void media::av1_extra_search ( av1_decoder& decoder, av1_lane& lane ) {
	av1_block& b = lane.block;
	const av1_header& header = decoder.header;
	int32_t width = base::least ( base::least ( 16, b.w4 ), header.mi_cols - b.col );
	int32_t height = base::least ( base::least ( 16, b.h4 ), header.mi_rows - b.row );
	int32_t size = base::least ( width, height );
	bool above = b.avail_u;
	bool left = b.avail_l;

	if ( b.ref [ 1 ] > 0 ) {
		if ( b.num_mv_found >= 2 )
			return;

		int32_t id [ 2 ] [ 2 ] [ 2 ] = { };
		int32_t diff [ 2 ] [ 2 ] [ 2 ] = { };
		int32_t id_count [ 2 ] = { };
		int32_t diff_count [ 2 ] = { };

		for ( int32_t pass = 0; pass < 2; pass++ ) {
			bool usable = pass == 0 ? above : left;

			for ( int32_t idx = 0; usable && idx < size; ) {
				const av1_mi& candidate = pass == 0 ? av1_mi_at ( decoder, b.row - 1, b.col + idx ) : av1_mi_at ( decoder, b.row + idx, b.col - 1 );

				for ( int32_t k = 0; k < 2; k++ ) {
					int32_t frame = candidate.ref [ k ];

					for ( int32_t c = 0; c < 2; c++ ) {
						if ( frame == b.ref [ c ] && id_count [ c ] < 2 ) {
							id [ c ] [ id_count [ c ] ] [ 0 ] = candidate.mv [ k ] [ 0 ];
							id [ c ] [ id_count [ c ] ] [ 1 ] = candidate.mv [ k ] [ 1 ];
							id_count [ c ]++;
						} else if ( frame > 0 && diff_count [ c ] < 2 ) {
							int32_t mv [ 2 ] = { candidate.mv [ k ] [ 0 ], candidate.mv [ k ] [ 1 ] };

							if ( header.sign_bias [ frame ] != header.sign_bias [ b.ref [ c ] ] ) {
								mv [ 0 ] = -mv [ 0 ];
								mv [ 1 ] = -mv [ 1 ];
							}

							diff [ c ] [ diff_count [ c ] ] [ 0 ] = mv [ 0 ];
							diff [ c ] [ diff_count [ c ] ] [ 1 ] = mv [ 1 ];
							diff_count [ c ]++;
						}
					}
				}

				idx += pass == 0 ? av1_block_wide [ candidate.size ] >> 2 : av1_block_high [ candidate.size ] >> 2;
			}
		}

		int32_t list [ 2 ] [ 2 ] [ 2 ] = { };

		for ( int32_t c = 0; c < 2; c++ ) {
			int32_t k = 0;

			for ( int32_t i = 0; i < id_count [ c ] && k < 2; i++, k++ ) {
				list [ k ] [ c ] [ 0 ] = id [ c ] [ i ] [ 0 ];
				list [ k ] [ c ] [ 1 ] = id [ c ] [ i ] [ 1 ];
			}

			for ( int32_t i = 0; i < diff_count [ c ] && k < 2; i++, k++ ) {
				list [ k ] [ c ] [ 0 ] = diff [ c ] [ i ] [ 0 ];
				list [ k ] [ c ] [ 1 ] = diff [ c ] [ i ] [ 1 ];
			}

			for ( ; k < 2; k++ ) {
				list [ k ] [ c ] [ 0 ] = b.global_mvs [ c ] [ 0 ];
				list [ k ] [ c ] [ 1 ] = b.global_mvs [ c ] [ 1 ];
			}
		}

		if ( b.num_mv_found == 1 ) {
			const av1_candidate& first = b.stack [ 0 ];
			int32_t pick = list [ 0 ] [ 0 ] [ 0 ] == first.mv [ 0 ] [ 0 ] && list [ 0 ] [ 0 ] [ 1 ] == first.mv [ 0 ] [ 1 ] && list [ 0 ] [ 1 ] [ 0 ] == first.mv [ 1 ] [ 0 ] && list [ 0 ] [ 1 ] [ 1 ] == first.mv [ 1 ] [ 1 ] ? 1 : 0;

			for ( int32_t c = 0; c < 2; c++ )
				for ( int32_t i = 0; i < 2; i++ )
					b.stack [ 1 ].mv [ c ] [ i ] = static_cast < int16_t > ( list [ pick ] [ c ] [ i ] );

			b.stack [ 1 ].weight = 2;
			b.num_mv_found = 2;
		} else {
			for ( int32_t k = 0; k < 2; k++ ) {
				for ( int32_t c = 0; c < 2; c++ )
					for ( int32_t i = 0; i < 2; i++ )
						b.stack [ k ].mv [ c ] [ i ] = static_cast < int16_t > ( list [ k ] [ c ] [ i ] );

				b.stack [ k ].weight = 2;
			}

			b.num_mv_found = 2;
		}

		return;
	}

	for ( int32_t pass = 0; pass < 2; pass++ ) {
		bool usable = pass == 0 ? above : left;

		for ( int32_t idx = 0; usable && idx < size && b.num_mv_found < 2; ) {
			const av1_mi& candidate = pass == 0 ? av1_mi_at ( decoder, b.row - 1, b.col + idx ) : av1_mi_at ( decoder, b.row + idx, b.col - 1 );

			for ( int32_t k = 0; k < 2; k++ ) {
				if ( candidate.ref [ k ] <= 0 )
					continue;

				int32_t mv [ 2 ] = { candidate.mv [ k ] [ 0 ], candidate.mv [ k ] [ 1 ] };

				if ( header.sign_bias [ candidate.ref [ k ] ] != header.sign_bias [ b.ref [ 0 ] ] ) {
					mv [ 0 ] = -mv [ 0 ];
					mv [ 1 ] = -mv [ 1 ];
				}

				int32_t i = 0;

				for ( ; i < b.num_mv_found; i++ )
					if ( b.stack [ i ].mv [ 0 ] [ 0 ] == mv [ 0 ] && b.stack [ i ].mv [ 0 ] [ 1 ] == mv [ 1 ] )
						break;

				if ( i == b.num_mv_found ) {
					b.stack [ i ].mv [ 0 ] [ 0 ] = static_cast < int16_t > ( mv [ 0 ] );
					b.stack [ i ].mv [ 0 ] [ 1 ] = static_cast < int16_t > ( mv [ 1 ] );
					b.stack [ i ].weight = 2;
					b.num_mv_found++;
				}
			}

			idx += pass == 0 ? av1_block_wide [ candidate.size ] >> 2 : av1_block_high [ candidate.size ] >> 2;
		}
	}
}

void media::av1_clamp_stack ( av1_decoder& decoder, av1_lane& lane ) {
	av1_block& b = lane.block;
	const av1_header& header = decoder.header;
	int32_t bw = av1_block_wide [ b.size ];
	int32_t bh = av1_block_high [ b.size ];
	int32_t left = -( b.col * 4 * 8 ) - bw * 8 - 128;
	int32_t right = ( header.mi_cols - b.w4 - b.col ) * 4 * 8 + bw * 8 + 128;
	int32_t top = -( b.row * 4 * 8 ) - bh * 8 - 128;
	int32_t bottom = ( header.mi_rows - b.h4 - b.row ) * 4 * 8 + bh * 8 + 128;
	int32_t lists = b.ref [ 1 ] > 0 ? 2 : 1;

	for ( int32_t i = 0; i < b.num_mv_found; i++ ) {
		for ( int32_t k = 0; k < lists; k++ ) {
			b.stack [ i ].mv [ k ] [ 0 ] = static_cast < int16_t > ( base::clamp ( static_cast < int32_t > ( b.stack [ i ].mv [ k ] [ 0 ] ), top, bottom ) );
			b.stack [ i ].mv [ k ] [ 1 ] = static_cast < int16_t > ( base::clamp ( static_cast < int32_t > ( b.stack [ i ].mv [ k ] [ 1 ] ), left, right ) );
		}
	}
}

void media::av1_find_mv_stack ( av1_decoder& decoder, av1_lane& lane, bool compound ) {
	av1_block& b = lane.block;
	const av1_header& header = decoder.header;
	int32_t mode_context = 0;

	b.num_mv_found = 0;
	b.new_mv_count = 0;

	for ( int32_t i = 0; i < 8; i++ )
		b.stack [ i ] = av1_candidate ( );

	b.global_mvs [ 0 ] [ 0 ] = b.global_mvs [ 0 ] [ 1 ] = 0;
	b.global_mvs [ 1 ] [ 0 ] = b.global_mvs [ 1 ] [ 1 ] = 0;

	if ( b.ref [ 0 ] > 0 ) {
		av1_global_vector ( decoder, lane, b.ref [ 0 ], b.global_mvs [ 0 ] );

		if ( compound )
			av1_global_vector ( decoder, lane, b.ref [ 1 ], b.global_mvs [ 1 ] );
	}

	b.first_horizontal = b.w4 > b.h4 && !( b.row & ( b.w4 - 1 ) );
	b.last_vertical = b.w4 < b.h4 && !( ( b.col + b.w4 ) & ( b.h4 - 1 ) );

	bool top_right = av1_top_right ( decoder, lane );
	int32_t row_adjust = b.h4 < 2 && ( b.row & 1 ) ? 1 : 0;
	int32_t col_adjust = b.w4 < 2 && ( b.col & 1 ) ? 1 : 0;
	int32_t max_row = 0;
	int32_t max_col = 0;
	int32_t processed_rows = 0;
	int32_t processed_cols = 0;

	if ( b.avail_u ) {
		max_row = -( 3 << 1 ) + row_adjust;

		if ( b.h4 < 2 )
			max_row = -( 2 << 1 ) + row_adjust;

		max_row = base::clamp ( max_row, lane.tile_row_start - b.row, lane.tile_row_end - b.row - 1 );
	}

	if ( b.avail_l ) {
		max_col = -( 3 << 1 ) + col_adjust;

		if ( b.w4 < 2 )
			max_col = -( 2 << 1 ) + col_adjust;

		max_col = base::clamp ( max_col, lane.tile_col_start - b.col, lane.tile_col_end - b.col - 1 );
	}

	int32_t row_matches = 0;
	int32_t col_matches = 0;
	int32_t new_mvs = 0;

	if ( ( max_row < 0 ? -max_row : max_row ) >= 1 )
		av1_scan_row ( decoder, lane, -1, max_row, processed_rows, row_matches, new_mvs );

	if ( ( max_col < 0 ? -max_col : max_col ) >= 1 )
		av1_scan_col ( decoder, lane, -1, max_col, processed_cols, col_matches, new_mvs );

	if ( top_right )
		av1_scan_point ( decoder, lane, -1, b.w4, row_matches, new_mvs );

	int32_t nearest_match = ( row_matches > 0 ? 1 : 0 ) + ( col_matches > 0 ? 1 : 0 );
	int32_t nearest_count = b.num_mv_found;

	for ( int32_t i = 0; i < nearest_count; i++ )
		b.stack [ i ].weight += 640;

	if ( header.use_ref_mvs ) {
		bool available = false;
		int32_t voffset = base::most ( 2, b.h4 );
		int32_t hoffset = base::most ( 2, b.w4 );
		int32_t row_end = base::least ( b.h4, 16 );
		int32_t col_end = base::least ( b.w4, 16 );
		int32_t step_h = b.h4 >= 16 ? 4 : 2;
		int32_t step_w = b.w4 >= 16 ? 4 : 2;
		bool extension = b.h4 >= 2 && b.h4 < 16 && b.w4 >= 2 && b.w4 < 16;

		for ( int32_t row = 0; row < row_end; row += step_h ) {
			for ( int32_t col = 0; col < col_end; col += step_w ) {
				bool found = av1_add_temporal ( decoder, lane, row, col, mode_context );

				if ( row == 0 && col == 0 )
					available = found;
			}
		}

		if ( !available )
			mode_context |= 1 << 3;

		int32_t samples [ 3 ] [ 2 ] = { { voffset, -2 }, { voffset, hoffset }, { voffset - 2, hoffset } };

		for ( int32_t i = 0; i < 3 && extension; i++ ) {
			int32_t row = samples [ i ] [ 0 ];
			int32_t col = samples [ i ] [ 1 ];
			int32_t sb_row = ( b.row & 15 ) + row;
			int32_t sb_col = ( b.col & 15 ) + col;

			if ( sb_row < 0 || sb_row >= 16 || sb_col < 0 || sb_col >= 16 )
				continue;

			av1_add_temporal ( decoder, lane, row, col, mode_context );
		}
	}

	int32_t ignore = 0;

	av1_scan_point ( decoder, lane, -1, -1, row_matches, ignore );

	for ( int32_t idx = 2; idx <= 3; idx++ ) {
		int32_t row_offset = -( idx << 1 ) + 1 + row_adjust;
		int32_t col_offset = -( idx << 1 ) + 1 + col_adjust;
		int32_t abs_row = row_offset < 0 ? -row_offset : row_offset;
		int32_t abs_col = col_offset < 0 ? -col_offset : col_offset;
		int32_t abs_max_row = max_row < 0 ? -max_row : max_row;
		int32_t abs_max_col = max_col < 0 ? -max_col : max_col;

		if ( abs_row <= abs_max_row && abs_row > processed_rows )
			av1_scan_row ( decoder, lane, row_offset, max_row, processed_rows, row_matches, ignore );

		if ( abs_col <= abs_max_col && abs_col > processed_cols )
			av1_scan_col ( decoder, lane, col_offset, max_col, processed_cols, col_matches, ignore );
	}

	int32_t total_match = ( row_matches > 0 ? 1 : 0 ) + ( col_matches > 0 ? 1 : 0 );

	if ( nearest_match == 0 ) {
		if ( total_match >= 1 )
			mode_context |= 1;

		if ( total_match == 1 )
			mode_context |= 1 << 4;
		else if ( total_match >= 2 )
			mode_context |= 2 << 4;
	} else if ( nearest_match == 1 ) {
		mode_context |= new_mvs > 0 ? 2 : 3;

		if ( total_match == 1 )
			mode_context |= 3 << 4;
		else if ( total_match >= 2 )
			mode_context |= 4 << 4;
	} else {
		mode_context |= new_mvs >= 1 ? 4 : 5;
		mode_context |= 5 << 4;
	}

	for ( int32_t length = nearest_count; length > 0; ) {
		int32_t last = 0;

		for ( int32_t idx = 1; idx < length; idx++ ) {
			if ( b.stack [ idx - 1 ].weight < b.stack [ idx ].weight ) {
				av1_candidate swap = b.stack [ idx - 1 ];

				b.stack [ idx - 1 ] = b.stack [ idx ];
				b.stack [ idx ] = swap;
				last = idx;
			}
		}

		length = last;
	}

	for ( int32_t length = b.num_mv_found; length > nearest_count; ) {
		int32_t last = nearest_count;

		for ( int32_t idx = nearest_count + 1; idx < length; idx++ ) {
			if ( b.stack [ idx - 1 ].weight < b.stack [ idx ].weight ) {
				av1_candidate swap = b.stack [ idx - 1 ];

				b.stack [ idx - 1 ] = b.stack [ idx ];
				b.stack [ idx ] = swap;
				last = idx;
			}
		}

		length = last;
	}

	av1_extra_search ( decoder, lane );
	av1_clamp_stack ( decoder, lane );

	b.new_mv_ctx = mode_context & 7;
	b.zero_mv_ctx = ( mode_context >> 3 ) & 1;
	b.ref_mv_ctx = ( mode_context >> 4 ) & 15;

	for ( int32_t idx = 0; idx < 3; idx++ ) {
		int32_t first = b.stack [ idx ].weight;
		int32_t second = idx + 1 < 8 ? b.stack [ idx + 1 ].weight : 0;

		if ( first >= 640 && second >= 640 )
			b.drl_ctx [ idx ] = 0;
		else if ( first >= 640 && second < 640 )
			b.drl_ctx [ idx ] = 1;
		else if ( first < 640 && second < 640 )
			b.drl_ctx [ idx ] = 2;
		else
			b.drl_ctx [ idx ] = 0;
	}
}

int32_t media::av1_read_mv_component ( av1_decoder& decoder, av1_lane& lane, int32_t context, int32_t component, bool subpel, bool high ) {
	av1_cdfs& cdfs = lane.cdfs;
	int32_t sign = av1_read ( decoder, lane, cdfs.mv_sign [ context ] [ component ], 2 );
	int32_t mv_class = av1_read ( decoder, lane, cdfs.mv_class [ context ] [ component ], 11 );
	int32_t magnitude = 0;
	int32_t d = 0;
	int32_t fraction = 3;
	int32_t precision = 1;

	if ( mv_class == 0 ) {
		d = av1_read ( decoder, lane, cdfs.mv_class0 [ context ] [ component ], 2 );

		if ( subpel ) {
			fraction = av1_read ( decoder, lane, cdfs.mv_class0_fp [ context ] [ component ] [ d ], 4 );
			precision = high ? av1_read ( decoder, lane, cdfs.mv_class0_hp [ context ] [ component ], 2 ) : 1;
		}
	} else {
		for ( int32_t i = 0; i < mv_class; i++ )
			d |= av1_read ( decoder, lane, cdfs.mv_bits [ context ] [ component ] [ i ], 2 ) << i;

		magnitude = 2 << ( mv_class + 2 );

		if ( subpel ) {
			fraction = av1_read ( decoder, lane, cdfs.mv_fp [ context ] [ component ], 4 );
			precision = high ? av1_read ( decoder, lane, cdfs.mv_hp [ context ] [ component ], 2 ) : 1;
		}
	}

	magnitude += ( ( d << 3 ) | ( fraction << 1 ) | precision ) + 1;

	return sign ? -magnitude : magnitude;
}

void media::av1_read_mv ( av1_decoder& decoder, av1_lane& lane, int32_t list, const int32_t* reference ) {
	av1_block& b = lane.block;
	const av1_header& header = decoder.header;
	int32_t context = b.intrabc ? 1 : 0;
	bool subpel = !header.integer_mv && !b.intrabc;
	bool high = subpel && header.high_precision_mv;
	int32_t joint = av1_read ( decoder, lane, lane.cdfs.mv_joints [ context ], 4 );
	int32_t diff [ 2 ] = { };

	if ( joint == 2 || joint == 3 )
		diff [ 0 ] = av1_read_mv_component ( decoder, lane, context, 0, subpel, high );

	if ( joint == 1 || joint == 3 )
		diff [ 1 ] = av1_read_mv_component ( decoder, lane, context, 1, subpel, high );

	b.mv [ list ] [ 0 ] = reference [ 0 ] + diff [ 0 ];
	b.mv [ list ] [ 1 ] = reference [ 1 ] + diff [ 1 ];
}

void media::av1_assign_mv ( av1_decoder& decoder, av1_lane& lane, bool compound ) {
	av1_block& b = lane.block;
	const av1_header& header = decoder.header;

	if ( b.intrabc ) {
		int32_t list [ 2 ] [ 2 ] = { };

		for ( int32_t k = 0; k < 2; k++ ) {
			if ( k < b.num_mv_found ) {
				list [ k ] [ 0 ] = b.stack [ k ].mv [ 0 ] [ 0 ];
				list [ k ] [ 1 ] = b.stack [ k ].mv [ 0 ] [ 1 ];
			}

			av1_lower_precision ( list [ k ], false, false );
		}

		int32_t reference [ 2 ] = { list [ 0 ] [ 0 ], list [ 0 ] [ 1 ] };

		if ( reference [ 0 ] == 0 && reference [ 1 ] == 0 ) {
			reference [ 0 ] = list [ 1 ] [ 0 ];
			reference [ 1 ] = list [ 1 ] [ 1 ];
		}

		if ( reference [ 0 ] == 0 && reference [ 1 ] == 0 ) {
			int32_t superblock = decoder.sequence.use_128 ? 32 : 16;

			if ( b.row - superblock < lane.tile_row_start ) {
				reference [ 0 ] = 0;
				reference [ 1 ] = ( -4 * superblock - 256 ) * 8;
			} else {
				reference [ 0 ] = -4 * superblock * 8;
				reference [ 1 ] = 0;
			}
		}

		reference [ 0 ] = ( reference [ 0 ] >> 3 ) * 8;
		reference [ 1 ] = ( reference [ 1 ] >> 3 ) * 8;
		av1_read_mv ( decoder, lane, 0, reference );
		b.mv [ 0 ] [ 0 ] = ( b.mv [ 0 ] [ 0 ] >> 3 ) * 8;
		b.mv [ 0 ] [ 1 ] = ( b.mv [ 0 ] [ 1 ] >> 3 ) * 8;
		b.ref [ 0 ] = 0;
		b.ref [ 1 ] = -1;

		return;
	}

	int32_t nearest [ 2 ] [ 2 ] = { };
	int32_t near [ 2 ] [ 2 ] = { };

	if ( !compound ) {
		int32_t picks [ 3 ] = { 0, b.y_mode == av1_near_mv ? b.ref_mv_idx : 1, b.ref_mv_idx };
		int32_t list [ 3 ] [ 2 ] = { };

		for ( int32_t k = 0; k < 3; k++ ) {
			int32_t pick = picks [ k ];

			if ( pick < b.num_mv_found ) {
				list [ k ] [ 0 ] = b.stack [ pick ].mv [ 0 ] [ 0 ];
				list [ k ] [ 1 ] = b.stack [ pick ].mv [ 0 ] [ 1 ];
			} else {
				list [ k ] [ 0 ] = b.global_mvs [ 0 ] [ 0 ];
				list [ k ] [ 1 ] = b.global_mvs [ 0 ] [ 1 ];
			}

			av1_lower_precision ( list [ k ], header.high_precision_mv, header.integer_mv );
		}

		nearest [ 0 ] [ 0 ] = list [ 0 ] [ 0 ];
		nearest [ 0 ] [ 1 ] = list [ 0 ] [ 1 ];
		near [ 0 ] [ 0 ] = list [ 1 ] [ 0 ];
		near [ 0 ] [ 1 ] = list [ 1 ] [ 1 ];
		near [ 1 ] [ 0 ] = list [ 2 ] [ 0 ];
		near [ 1 ] [ 1 ] = list [ 2 ] [ 1 ];
	} else if ( b.y_mode != av1_global_global ) {
		int32_t index = b.ref_mv_idx;

		for ( int32_t k = 0; k < 2; k++ ) {
			nearest [ k ] [ 0 ] = b.stack [ 0 ].mv [ k ] [ 0 ];
			nearest [ k ] [ 1 ] = b.stack [ 0 ].mv [ k ] [ 1 ];
			near [ k ] [ 0 ] = b.stack [ index ].mv [ k ] [ 0 ];
			near [ k ] [ 1 ] = b.stack [ index ].mv [ k ] [ 1 ];
			av1_lower_precision ( nearest [ k ], header.high_precision_mv, header.integer_mv );
			av1_lower_precision ( near [ k ], header.high_precision_mv, header.integer_mv );
		}
	}

	int32_t reference [ 2 ] [ 2 ] = { { nearest [ 0 ] [ 0 ], nearest [ 0 ] [ 1 ] }, { nearest [ 1 ] [ 0 ], nearest [ 1 ] [ 1 ] } };

	if ( compound ) {
		int32_t index = b.ref_mv_idx;
		bool first_new = b.y_mode == av1_new_new || b.y_mode == av1_new_nearest || b.y_mode == av1_new_near;
		bool second_new = b.y_mode == av1_new_new || b.y_mode == av1_nearest_new || b.y_mode == av1_near_new;

		for ( int32_t k = 0; k < 2; k++ ) {
			bool fresh = k == 0 ? first_new : second_new;

			if ( !fresh )
				continue;

			reference [ k ] [ 0 ] = b.stack [ index ].mv [ k ] [ 0 ];
			reference [ k ] [ 1 ] = b.stack [ index ].mv [ k ] [ 1 ];
			av1_lower_precision ( reference [ k ], header.high_precision_mv, header.integer_mv );
		}
	} else if ( b.y_mode == av1_new_mv ) {
		reference [ 0 ] [ 0 ] = near [ 1 ] [ 0 ];
		reference [ 0 ] [ 1 ] = near [ 1 ] [ 1 ];
	}

	switch ( b.y_mode ) {
		case av1_new_mv:
			av1_read_mv ( decoder, lane, 0, reference [ 0 ] );
			break;
		case av1_nearest_mv:
			b.mv [ 0 ] [ 0 ] = nearest [ 0 ] [ 0 ];
			b.mv [ 0 ] [ 1 ] = nearest [ 0 ] [ 1 ];
			break;
		case av1_near_mv:
			b.mv [ 0 ] [ 0 ] = near [ 0 ] [ 0 ];
			b.mv [ 0 ] [ 1 ] = near [ 0 ] [ 1 ];
			break;
		case av1_global_mv:
			b.mv [ 0 ] [ 0 ] = b.global_mvs [ 0 ] [ 0 ];
			b.mv [ 0 ] [ 1 ] = b.global_mvs [ 0 ] [ 1 ];
			break;
		case av1_new_new:
			av1_read_mv ( decoder, lane, 0, reference [ 0 ] );
			av1_read_mv ( decoder, lane, 1, reference [ 1 ] );
			break;
		case av1_nearest_nearest:
			for ( int32_t k = 0; k < 2; k++ ) {
				b.mv [ k ] [ 0 ] = nearest [ k ] [ 0 ];
				b.mv [ k ] [ 1 ] = nearest [ k ] [ 1 ];
			}
			break;
		case av1_near_near:
			for ( int32_t k = 0; k < 2; k++ ) {
				b.mv [ k ] [ 0 ] = near [ k ] [ 0 ];
				b.mv [ k ] [ 1 ] = near [ k ] [ 1 ];
			}
			break;
		case av1_new_nearest:
			av1_read_mv ( decoder, lane, 0, reference [ 0 ] );
			b.mv [ 1 ] [ 0 ] = nearest [ 1 ] [ 0 ];
			b.mv [ 1 ] [ 1 ] = nearest [ 1 ] [ 1 ];
			break;
		case av1_nearest_new:
			b.mv [ 0 ] [ 0 ] = nearest [ 0 ] [ 0 ];
			b.mv [ 0 ] [ 1 ] = nearest [ 0 ] [ 1 ];
			av1_read_mv ( decoder, lane, 1, reference [ 1 ] );
			break;
		case av1_near_new:
			b.mv [ 0 ] [ 0 ] = near [ 0 ] [ 0 ];
			b.mv [ 0 ] [ 1 ] = near [ 0 ] [ 1 ];
			av1_read_mv ( decoder, lane, 1, reference [ 1 ] );
			break;
		case av1_new_near:
			av1_read_mv ( decoder, lane, 0, reference [ 0 ] );
			b.mv [ 1 ] [ 0 ] = near [ 1 ] [ 0 ];
			b.mv [ 1 ] [ 1 ] = near [ 1 ] [ 1 ];
			break;
		default:
			for ( int32_t k = 0; k < 2; k++ ) {
				b.mv [ k ] [ 0 ] = b.global_mvs [ k ] [ 0 ];
				b.mv [ k ] [ 1 ] = b.global_mvs [ k ] [ 1 ];
			}
			break;
	}
}

bool media::av1_scaled ( const av1_decoder& decoder, int32_t ref ) {
	const av1_header& header = decoder.header;
	int32_t slot = decoder.ref_map [ header.ref_idx [ ref - 1 ] ];

	if ( slot < 0 )
		return false;

	const av1_frame& frame = decoder.pool [ slot ];
	int32_t x_scale = ( ( frame.upscaled_width << 14 ) + header.width / 2 ) / header.width;
	int32_t y_scale = ( ( frame.height << 14 ) + header.height / 2 ) / header.height;

	return x_scale != ( 1 << 14 ) || y_scale != ( 1 << 14 );
}

bool media::av1_overlappable ( av1_decoder& decoder, av1_lane& lane ) {
	av1_block& b = lane.block;
	const av1_header& header = decoder.header;

	if ( b.avail_u ) {
		int32_t end = base::least ( b.col + b.w4, header.mi_cols );

		for ( int32_t col = b.col; col < end; ) {
			const av1_mi* candidate = &av1_mi_at ( decoder, b.row - 1, col );
			int32_t step = base::least ( av1_block_wide [ candidate->size ] >> 2, 16 );

			if ( step == 1 ) {
				col &= ~1;
				candidate = &av1_mi_at ( decoder, b.row - 1, col + 1 );
				step = 2;
			}

			if ( candidate->is_inter )
				return true;

			col += step;
		}
	}

	if ( b.avail_l ) {
		int32_t end = base::least ( b.row + b.h4, header.mi_rows );

		for ( int32_t row = b.row; row < end; ) {
			const av1_mi* candidate = &av1_mi_at ( decoder, row, b.col - 1 );
			int32_t step = base::least ( av1_block_high [ candidate->size ] >> 2, 16 );

			if ( step == 1 ) {
				row &= ~1;
				candidate = &av1_mi_at ( decoder, row + 1, b.col - 1 );
				step = 2;
			}

			if ( candidate->is_inter )
				return true;

			row += step;
		}
	}

	return false;
}

void media::av1_add_sample ( av1_decoder& decoder, av1_lane& lane, int32_t row_offset, int32_t col_offset ) {
	av1_block& b = lane.block;

	if ( b.num_samples_scanned >= 8 )
		return;

	const av1_mi& candidate = av1_mi_at ( decoder, b.row + row_offset, b.col + col_offset );

	if ( candidate.ref [ 0 ] != b.ref [ 0 ] || candidate.ref [ 1 ] != -1 )
		return;

	int32_t bw = av1_block_wide [ candidate.size ];
	int32_t bh = av1_block_high [ candidate.size ];
	int32_t cand_row = ( b.row + row_offset ) & ~( ( bh >> 2 ) - 1 );
	int32_t cand_col = ( b.col + col_offset ) & ~( ( bw >> 2 ) - 1 );
	int32_t mid_y = cand_row * 4 + bh / 2 - 1;
	int32_t mid_x = cand_col * 4 + bw / 2 - 1;
	int32_t y = mid_y - b.row * 4;
	int32_t x = mid_x - b.col * 4;
	int32_t* sample = b.candidates [ b.num_samples_scanned ];

	sample [ 0 ] = y * 8;
	sample [ 1 ] = x * 8;
	sample [ 2 ] = y * 8 + candidate.mv [ 0 ] [ 0 ];
	sample [ 3 ] = x * 8 + candidate.mv [ 0 ] [ 1 ];
	b.num_samples_scanned++;
}

void media::av1_find_warp_samples ( av1_decoder& decoder, av1_lane& lane ) {
	av1_block& b = lane.block;
	const av1_header& header = decoder.header;
	bool do_top_left = true;
	bool do_top_right = true;

	b.num_samples = 0;
	b.num_samples_scanned = 0;

	if ( b.avail_u ) {
		const av1_mi& above = av1_mi_at ( decoder, b.row - 1, b.col );
		int32_t width = av1_block_wide [ above.size ] >> 2;

		if ( b.w4 <= width ) {
			int32_t col_offset = -( b.col % width );

			if ( col_offset < 0 )
				do_top_left = false;

			if ( col_offset + width > b.w4 )
				do_top_right = false;

			av1_add_sample ( decoder, lane, -1, 0 );
		} else {
			for ( int32_t i = 0; i < base::least ( b.w4, header.mi_cols - b.col ); ) {
				const av1_mi& candidate = av1_mi_at ( decoder, b.row - 1, b.col + i );

				av1_add_sample ( decoder, lane, -1, i );
				i += av1_block_wide [ candidate.size ] >> 2;
			}
		}
	}

	if ( b.avail_l ) {
		const av1_mi& left = av1_mi_at ( decoder, b.row, b.col - 1 );
		int32_t height = av1_block_high [ left.size ] >> 2;

		if ( b.h4 <= height ) {
			int32_t row_offset = -( b.row % height );

			if ( row_offset < 0 )
				do_top_left = false;

			av1_add_sample ( decoder, lane, 0, -1 );
		} else {
			for ( int32_t i = 0; i < base::least ( b.h4, header.mi_rows - b.row ); ) {
				const av1_mi& candidate = av1_mi_at ( decoder, b.row + i, b.col - 1 );

				av1_add_sample ( decoder, lane, i, -1 );
				i += av1_block_high [ candidate.size ] >> 2;
			}
		}
	}

	if ( do_top_left && b.avail_u && b.avail_l )
		av1_add_sample ( decoder, lane, -1, -1 );

	if ( do_top_right && av1_top_right ( decoder, lane ) && av1_inside ( decoder, lane, b.row - 1, b.col + b.w4 ) )
		av1_add_sample ( decoder, lane, -1, b.w4 );

	b.num_samples = b.num_samples_scanned;
}

bool media::av1_motion_projection ( av1_decoder& decoder, int32_t source, int32_t direction ) {
	const av1_header& header = decoder.header;
	int32_t slot = decoder.ref_map [ header.ref_idx [ source - 1 ] ];

	if ( slot < 0 )
		return false;

	const av1_frame& start = decoder.pool [ slot ];

	if ( start.frame_type == av1_key_frame || start.frame_type == av1_intra_only )
		return false;

	if ( start.mi_rows != header.mi_rows || start.mi_cols != header.mi_cols || start.mf_refs.empty ( ) )
		return false;

	int32_t offsets [ 8 ] = { };
	int32_t to_current = av1_relative_distance ( decoder, start.order_hint, header.order_hint );

	for ( int32_t ref = 1; ref <= 7; ref++ )
		offsets [ ref ] = av1_relative_distance ( decoder, start.order_hint, start.saved_order_hints [ ref ] );

	if ( direction == 2 )
		to_current = -to_current;

	int32_t rows = header.mi_rows >> 1;
	int32_t cols = header.mi_cols >> 1;

	for ( int32_t row = 0; row < rows; row++ ) {
		for ( int32_t col = 0; col < cols; col++ ) {
			int32_t index = row * cols + col;
			int32_t ref = start.mf_refs [ index ];

			if ( ref <= 0 )
				continue;

			int32_t ref_offset = offsets [ ref ];

			if ( !( ref_offset > 0 && ref_offset <= 31 && to_current <= 31 && to_current >= -31 ) )
				continue;

			const int16_t* mv = start.mf_mvs.data ( ) + index * 2;
			int32_t projected [ 2 ] = { };

			av1_project ( projected, mv, to_current, ref_offset );

			int32_t row_offset = projected [ 0 ] >= 0 ? projected [ 0 ] >> 6 : -( ( -projected [ 0 ] ) >> 6 );
			int32_t col_offset = projected [ 1 ] >= 0 ? projected [ 1 ] >> 6 : -( ( -projected [ 1 ] ) >> 6 );
			int32_t target_row = direction >> 1 ? row - row_offset : row + row_offset;
			int32_t target_col = direction >> 1 ? col - col_offset : col + col_offset;
			int32_t base_row = ( row >> 3 ) << 3;
			int32_t base_col = ( col >> 3 ) << 3;

			if ( target_row < 0 || target_row >= rows || target_col < 0 || target_col >= cols )
				continue;

			if ( target_row < base_row || target_row >= base_row + 8 || target_col < base_col - 8 || target_col >= base_col + 16 )
				continue;

			int32_t target = target_row * cols + target_col;

			decoder.motion_field [ target * 2 ] = mv [ 0 ];
			decoder.motion_field [ target * 2 + 1 ] = mv [ 1 ];
			decoder.motion_offset [ target ] = static_cast < int8_t > ( ref_offset );
		}
	}

	return true;
}

void media::av1_motion_field ( av1_decoder& decoder ) {
	const av1_header& header = decoder.header;
	int32_t count = ( header.mi_rows >> 1 ) * ( header.mi_cols >> 1 );

	decoder.motion_field.resize ( count * 2 );
	decoder.motion_offset.resize ( count );

	for ( int32_t i = 0; i < count; i++ ) {
		decoder.motion_field [ i * 2 ] = 0;
		decoder.motion_field [ i * 2 + 1 ] = 0;
		decoder.motion_offset [ i ] = 0;
	}

	if ( !header.use_ref_mvs || !decoder.sequence.order_hint )
		return;

	int32_t stamp = 2;
	int32_t last_slot = decoder.ref_map [ header.ref_idx [ 0 ] ];

	if ( last_slot >= 0 ) {
		int32_t alt_of_last = decoder.pool [ last_slot ].saved_order_hints [ av1_altref ];
		bool overlay = alt_of_last == header.order_hints [ av1_golden ];

		if ( !overlay )
			av1_motion_projection ( decoder, av1_last, 2 );

		stamp--;
	}

	if ( av1_relative_distance ( decoder, header.order_hints [ av1_bwdref ], header.order_hint ) > 0 && av1_motion_projection ( decoder, av1_bwdref, 0 ) )
		stamp--;

	if ( av1_relative_distance ( decoder, header.order_hints [ av1_altref2 ], header.order_hint ) > 0 && av1_motion_projection ( decoder, av1_altref2, 0 ) )
		stamp--;

	if ( av1_relative_distance ( decoder, header.order_hints [ av1_altref ], header.order_hint ) > 0 && stamp >= 0 && av1_motion_projection ( decoder, av1_altref, 0 ) )
		stamp--;

	if ( stamp >= 0 )
		av1_motion_projection ( decoder, 2, 2 );
}

void media::av1_store_motion ( av1_decoder& decoder ) {
	const av1_header& header = decoder.header;
	av1_frame& frame = decoder.pool [ decoder.current ];
	int32_t rows = header.mi_rows >> 1;
	int32_t cols = header.mi_cols >> 1;
	int32_t side [ 8 ] = { };

	frame.mf_refs.resize ( rows * cols );
	frame.mf_mvs.resize ( rows * cols * 2 );

	for ( int32_t ref = 1; ref <= 7; ref++ ) {
		if ( !decoder.sequence.order_hint || header.intra )
			continue;

		int32_t hint = header.order_hints [ ref ];

		if ( av1_relative_distance ( decoder, hint, header.order_hint ) > 0 )
			side [ ref ] = 1;
		else if ( hint == header.order_hint )
			side [ ref ] = -1;
	}

	for ( int32_t row = 0; row < rows; row++ ) {
		for ( int32_t col = 0; col < cols; col++ ) {
			const av1_mi& mi = decoder.mis [ ( row * 2 + 1 ) * header.mi_cols + col * 2 + 1 ];
			int32_t index = row * cols + col;

			frame.mf_refs [ index ] = -1;
			frame.mf_mvs [ index * 2 ] = 0;
			frame.mf_mvs [ index * 2 + 1 ] = 0;

			for ( int32_t k = 0; k < 2; k++ ) {
				int32_t ref = mi.ref [ k ];

				if ( ref <= 0 || !mi.is_inter || mi.intrabc )
					continue;

				if ( side [ ref ] )
					continue;

				if ( mi.mv [ k ] [ 0 ] > 4095 || mi.mv [ k ] [ 0 ] < -4095 || mi.mv [ k ] [ 1 ] > 4095 || mi.mv [ k ] [ 1 ] < -4095 )
					continue;

				frame.mf_refs [ index ] = static_cast < int8_t > ( ref );
				frame.mf_mvs [ index * 2 ] = mi.mv [ k ] [ 0 ];
				frame.mf_mvs [ index * 2 + 1 ] = mi.mv [ k ] [ 1 ];
			}
		}
	}
}