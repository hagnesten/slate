#include "media/video/vp9_modes/vp9_modes.h"
#include "media/video/vp9_tables/vp9_tables.h"
#include "media/video/vp9_lookup/vp9_lookup.h"

const media::vp9_block* media::vp9_above ( const vp9_decoder& with, int32_t mi_row, int32_t mi_col ) {
	return mi_row > 0 ? &with.blocks [ with.grid [ ( mi_row - 1 ) * with.mi_cols + mi_col ] ] : nullptr;
}

const media::vp9_block* media::vp9_left ( const vp9_decoder& with, vp9_lane& lane, int32_t mi_row, int32_t mi_col ) {
	return mi_col > lane.tile.col_start ? &with.blocks [ with.grid [ mi_row * with.mi_cols + mi_col - 1 ] ] : nullptr;
}

int32_t media::vp9_sub_mode ( const vp9_block& info, int32_t block ) {
	return info.size < 3 ? info.sub_modes [ block ] : info.mode;
}

int32_t media::vp9_read_segment ( vp9_decoder& into, vp9_lane& lane, int32_t mi_row, int32_t mi_col, int32_t x_mis, int32_t y_mis, bool intra, vp9_block& info ) {
	vp9_segmentation& segments = into.segments;

	if ( !segments.enabled )
		return 0;

	int32_t offset = mi_row * into.mi_cols + mi_col;
	int32_t predicted = 8;

	for ( int32_t y = 0; y < y_mis; y++ )
		for ( int32_t x = 0; x < x_mis; x++ )
			predicted = into.last_segment_map [ offset + y * into.mi_cols + x ] < predicted ? into.last_segment_map [ offset + y * into.mi_cols + x ] : predicted;

	if ( !segments.update_map ) {
		for ( int32_t y = 0; y < y_mis; y++ )
			for ( int32_t x = 0; x < x_mis; x++ )
				into.segment_map [ offset + y * into.mi_cols + x ] = into.last_segment_map [ offset + y * into.mi_cols + x ];

		return intra ? 0 : predicted;
	}

	int32_t segment = 0;

	if ( !intra && segments.temporal ) {
		const vp9_block* above = vp9_above ( into, mi_row, mi_col );
		const vp9_block* left = vp9_left ( into, lane, mi_row, mi_col );
		int32_t context = ( above ? above->predicted : 0 ) + ( left ? left->predicted : 0 );

		info.predicted = static_cast < uint8_t > ( vp8_bool ( lane.bools, segments.predict [ context ] ) );
		segment = info.predicted ? predicted : vp8_tree ( lane.bools, vp9_segment_tree, segments.tree );
	} else {
		segment = vp8_tree ( lane.bools, vp9_segment_tree, segments.tree );
	}

	for ( int32_t y = 0; y < y_mis; y++ )
		for ( int32_t x = 0; x < x_mis; x++ )
			into.segment_map [ offset + y * into.mi_cols + x ] = static_cast < uint8_t > ( segment );

	return segment;
}

int32_t media::vp9_read_tx ( vp9_decoder& into, vp9_lane& lane, const vp9_block& info, const vp9_block* above, const vp9_block* left, bool allow ) {
	int32_t biggest = vp9_max_tx [ info.size ];

	if ( !allow || into.tx_mode != 4 || info.size < 3 )
		return biggest < vp9_mode_tx [ into.tx_mode ] ? biggest : vp9_mode_tx [ into.tx_mode ];

	int32_t above_tx = above && !above->skip ? above->tx : biggest;
	int32_t left_tx = left && !left->skip ? left->tx : biggest;

	if ( !left )
		left_tx = above_tx;

	if ( !above )
		above_tx = left_tx;

	int32_t context = above_tx + left_tx > biggest ? 1 : 0;
	const uint8_t* probs = biggest == 1 ? into.probs.tx8 [ context ] : biggest == 2 ? into.probs.tx16 [ context ] : into.probs.tx32 [ context ];
	int32_t tx = vp8_bool ( lane.bools, probs [ 0 ] );

	if ( tx != 0 && biggest >= 2 ) {
		tx += vp8_bool ( lane.bools, probs [ 1 ] );

		if ( tx != 1 && biggest >= 3 )
			tx += vp8_bool ( lane.bools, probs [ 2 ] );
	}

	if ( biggest == 1 )
		lane.counts.tx8 [ context ] [ tx ]++;
	else if ( biggest == 2 )
		lane.counts.tx16 [ context ] [ tx ]++;
	else
		lane.counts.tx32 [ context ] [ tx ]++;

	return tx;
}

void media::vp9_read_intra_frame ( vp9_decoder& into, vp9_lane& lane, vp9_block& info, const vp9_block* above, const vp9_block* left ) {
	int32_t steps = info.size == 0 ? 4 : info.size < 3 ? 2 : 1;

	for ( int32_t step = 0; step < steps; step++ ) {
		int32_t block = info.size == 1 ? step : info.size == 2 ? step * 2 : step;
		int32_t above_mode = 0;
		int32_t left_mode = 0;

		if ( block == 0 || block == 1 )
			above_mode = above && above->ref [ 0 ] <= 0 ? vp9_sub_mode ( *above, block + 2 ) : 0;
		else
			above_mode = info.sub_modes [ block - 2 ];

		if ( block == 0 || block == 2 )
			left_mode = left && left->ref [ 0 ] <= 0 ? vp9_sub_mode ( *left, block + 1 ) : 0;
		else
			left_mode = info.sub_modes [ block - 1 ];

		int32_t mode = vp8_tree ( lane.bools, vp9_intra_tree, vp9_kf_y_mode_probs [ above_mode ] [ left_mode ] );

		if ( info.size >= 3 ) {
			info.mode = static_cast < uint8_t > ( mode );

			for ( int32_t i = 0; i < 4; i++ )
				info.sub_modes [ i ] = info.mode;
		} else if ( info.size == 0 ) {
			info.sub_modes [ block ] = static_cast < uint8_t > ( mode );
		} else if ( info.size == 1 ) {
			info.sub_modes [ block ] = info.sub_modes [ block + 2 ] = static_cast < uint8_t > ( mode );
		} else {
			info.sub_modes [ block ] = info.sub_modes [ block + 1 ] = static_cast < uint8_t > ( mode );
		}
	}

	if ( info.size < 3 )
		info.mode = info.sub_modes [ 3 ];

	info.uv_mode = static_cast < uint8_t > ( vp8_tree ( lane.bools, vp9_intra_tree, vp9_kf_uv_mode_probs [ info.mode ] ) );
}

void media::vp9_read_intra_block ( vp9_decoder& into, vp9_lane& lane, vp9_block& info ) {
	if ( info.size >= 3 ) {
		int32_t group = vp9_size_group [ info.size ];

		info.mode = static_cast < uint8_t > ( vp8_tree ( lane.bools, vp9_intra_tree, into.probs.y_mode [ group ] ) );
		lane.counts.y_mode [ group ] [ info.mode ]++;

		for ( int32_t i = 0; i < 4; i++ )
			info.sub_modes [ i ] = info.mode;
	} else {
		int32_t steps = info.size == 0 ? 4 : 2;

		for ( int32_t step = 0; step < steps; step++ ) {
			int32_t mode = vp8_tree ( lane.bools, vp9_intra_tree, into.probs.y_mode [ 0 ] );
			int32_t block = info.size == 2 ? step * 2 : step;

			lane.counts.y_mode [ 0 ] [ mode ]++;
			info.sub_modes [ block ] = static_cast < uint8_t > ( mode );

			if ( info.size == 1 )
				info.sub_modes [ block + 2 ] = static_cast < uint8_t > ( mode );
			else if ( info.size == 2 )
				info.sub_modes [ block + 1 ] = static_cast < uint8_t > ( mode );
		}

		info.mode = info.sub_modes [ 3 ];
	}

	info.uv_mode = static_cast < uint8_t > ( vp8_tree ( lane.bools, vp9_intra_tree, into.probs.uv_mode [ info.mode ] ) );
	lane.counts.uv_mode [ info.mode ] [ info.uv_mode ]++;
	info.filter = 3;
	info.ref [ 0 ] = vp9_intra;
	info.ref [ 1 ] = -1;
}

int32_t media::vp9_read_component ( vp9_decoder& into, vp9_lane& lane, int32_t which, bool hp ) {
	const vp9_probs& probs = into.probs;
	int32_t sign = vp8_bool ( lane.bools, probs.mv_sign [ which ] );
	int32_t kind = vp8_tree ( lane.bools, vp9_class_tree, probs.mv_class [ which ] );
	int32_t magnitude = 0;
	int32_t whole = 0;

	if ( kind == 0 ) {
		whole = vp8_bool ( lane.bools, probs.mv_class0 [ which ] );
	} else {
		for ( int32_t i = 0; i < kind; i++ )
			whole |= vp8_bool ( lane.bools, probs.mv_bits [ which ] [ i ] ) << i;

		magnitude = 2 << ( kind + 2 );
	}

	int32_t fraction = vp8_tree ( lane.bools, vp9_fraction_tree, kind == 0 ? probs.mv_class0_fr [ which ] [ whole ] : probs.mv_fr [ which ] );
	int32_t precise = hp ? vp8_bool ( lane.bools, kind == 0 ? probs.mv_class0_hp [ which ] : probs.mv_hp [ which ] ) : 1;

	magnitude += ( ( whole << 3 ) | ( fraction << 1 ) | precise ) + 1;

	return sign ? -magnitude : magnitude;
}

void media::vp9_count_component ( vp9_decoder& into, vp9_lane& lane, int32_t which, int32_t value ) {
	vp9_counts& counts = lane.counts;
	int32_t sign = value < 0 ? 1 : 0;
	int32_t z = ( sign ? -value : value ) - 1;
	int32_t kind = 0;

	if ( z >= 2 * 4096 ) {
		kind = 10;
	} else {
		int32_t n = z >> 3;

		while ( n >= 2 ) {
			kind++;
			n >>= 1;
		}
	}

	int32_t offset = z - ( kind ? 2 << ( kind + 2 ) : 0 );
	int32_t whole = offset >> 3;
	int32_t fraction = ( offset >> 1 ) & 3;
	int32_t precise = offset & 1;

	counts.mv_sign [ which ] [ sign ]++;
	counts.mv_class [ which ] [ kind ]++;

	if ( kind == 0 ) {
		counts.mv_class0 [ which ] [ whole ]++;
		counts.mv_class0_fr [ which ] [ whole ] [ fraction ]++;
		counts.mv_class0_hp [ which ] [ precise ]++;
	} else {
		for ( int32_t i = 0; i < kind; i++ )
			counts.mv_bits [ which ] [ i ] [ ( whole >> i ) & 1 ]++;

		counts.mv_fr [ which ] [ fraction ]++;
		counts.mv_hp [ which ] [ precise ]++;
	}
}

bool media::vp9_read_mv ( vp9_decoder& into, vp9_lane& lane, vp9_mv& mv, vp9_mv reference ) {
	int32_t joint = vp8_tree ( lane.bools, vp9_joint_tree, into.probs.mv_joint );
	int32_t row_size = reference.row < 0 ? -reference.row : reference.row;
	int32_t col_size = reference.col < 0 ? -reference.col : reference.col;
	bool hp = into.allow_hp && ( row_size >> 3 ) < 8 && ( col_size >> 3 ) < 8;
	int32_t row = 0;
	int32_t col = 0;

	if ( joint == 2 || joint == 3 )
		row = vp9_read_component ( into, lane, 0, hp );

	if ( joint == 1 || joint == 3 )
		col = vp9_read_component ( into, lane, 1, hp );

	lane.counts.mv_joint [ joint ]++;

	if ( row )
		vp9_count_component ( into, lane, 0, row );

	if ( col )
		vp9_count_component ( into, lane, 1, col );

	int32_t new_row = reference.row + row;
	int32_t new_col = reference.col + col;

	mv.row = static_cast < int16_t > ( new_row );
	mv.col = static_cast < int16_t > ( new_col );

	return new_row > -( 1 << 14 ) && new_row < ( 1 << 14 ) && new_col > -( 1 << 14 ) && new_col < ( 1 << 14 );
}

void media::vp9_read_refs ( vp9_decoder& into, vp9_lane& lane, vp9_block& info, const vp9_block* above, const vp9_block* left ) {
	vp9_segmentation& segments = into.segments;

	if ( segments.enabled && segments.feature [ info.segment ] [ 2 ] ) {
		info.ref [ 0 ] = static_cast < int8_t > ( segments.data [ info.segment ] [ 2 ] );
		info.ref [ 1 ] = -1;

		return;
	}

	int32_t mode = into.reference_mode;

	if ( mode == vp9_either ) {
		int32_t context = 1;

		if ( above && left ) {
			bool above_single = above->ref [ 1 ] <= 0;
			bool left_single = left->ref [ 1 ] <= 0;

			if ( above_single && left_single )
				context = ( above->ref [ 0 ] == into.fixed_ref ) ^ ( left->ref [ 0 ] == into.fixed_ref );
			else if ( above_single )
				context = 2 + ( above->ref [ 0 ] == into.fixed_ref || above->ref [ 0 ] <= 0 );
			else if ( left_single )
				context = 2 + ( left->ref [ 0 ] == into.fixed_ref || left->ref [ 0 ] <= 0 );
			else
				context = 4;
		} else if ( above || left ) {
			const vp9_block* edge = above ? above : left;

			context = edge->ref [ 1 ] <= 0 ? edge->ref [ 0 ] == into.fixed_ref : 3;
		}

		mode = vp8_bool ( lane.bools, into.probs.comp_mode [ context ] );
		lane.counts.comp_mode [ context ] [ mode ]++;
	}

	if ( mode == vp9_compound ) {
		int32_t fixed_index = into.sign_bias [ into.fixed_ref ];
		int32_t var_index = !fixed_index;
		int32_t var1 = into.var_ref [ 1 ];
		int32_t context = 2;

		if ( above && left ) {
			bool above_intra = above->ref [ 0 ] <= 0;
			bool left_intra = left->ref [ 0 ] <= 0;

			if ( above_intra && left_intra ) {
				context = 2;
			} else if ( above_intra || left_intra ) {
				const vp9_block* edge = above_intra ? left : above;

				context = edge->ref [ 1 ] <= 0 ? 1 + 2 * ( edge->ref [ 0 ] != var1 ) : 1 + 2 * ( edge->ref [ var_index ] != var1 );
			} else {
				bool left_single = left->ref [ 1 ] <= 0;
				bool above_single = above->ref [ 1 ] <= 0;
				int32_t above_var = above_single ? above->ref [ 0 ] : above->ref [ var_index ];
				int32_t left_var = left_single ? left->ref [ 0 ] : left->ref [ var_index ];

				if ( above_var == left_var && var1 == above_var ) {
					context = 0;
				} else if ( left_single && above_single ) {
					if ( ( above_var == into.fixed_ref && left_var == into.var_ref [ 0 ] ) || ( left_var == into.fixed_ref && above_var == into.var_ref [ 0 ] ) )
						context = 4;
					else if ( above_var == left_var )
						context = 3;
					else
						context = 1;
				} else if ( left_single || above_single ) {
					int32_t compound_var = left_single ? above_var : left_var;
					int32_t single_ref = above_single ? above_var : left_var;

					if ( compound_var == var1 && single_ref != var1 )
						context = 1;
					else if ( single_ref == var1 && compound_var != var1 )
						context = 2;
					else
						context = 4;
				} else if ( above_var == left_var ) {
					context = 4;
				} else {
					context = 2;
				}
			}
		} else if ( above || left ) {
			const vp9_block* edge = above ? above : left;

			if ( edge->ref [ 0 ] <= 0 )
				context = 2;
			else if ( edge->ref [ 1 ] > 0 )
				context = 4 * ( edge->ref [ var_index ] != var1 );
			else
				context = 3 * ( edge->ref [ 0 ] != var1 );
		}

		int32_t bit = vp8_bool ( lane.bools, into.probs.comp_ref [ context ] );

		lane.counts.comp_ref [ context ] [ bit ]++;
		info.ref [ fixed_index ] = static_cast < int8_t > ( into.fixed_ref );
		info.ref [ !fixed_index ] = static_cast < int8_t > ( into.var_ref [ bit ] );

		return;
	}

	int32_t context = 2;

	if ( above && left ) {
		bool above_intra = above->ref [ 0 ] <= 0;
		bool left_intra = left->ref [ 0 ] <= 0;

		if ( above_intra && left_intra ) {
			context = 2;
		} else if ( above_intra || left_intra ) {
			const vp9_block* edge = above_intra ? left : above;

			context = edge->ref [ 1 ] <= 0 ? 4 * ( edge->ref [ 0 ] == vp9_last ) : 1 + ( edge->ref [ 0 ] == vp9_last || edge->ref [ 1 ] == vp9_last );
		} else {
			bool above_second = above->ref [ 1 ] > 0;
			bool left_second = left->ref [ 1 ] > 0;
			int32_t above0 = above->ref [ 0 ];
			int32_t above1 = above->ref [ 1 ];
			int32_t left0 = left->ref [ 0 ];
			int32_t left1 = left->ref [ 1 ];

			if ( above_second && left_second ) {
				context = 1 + ( above0 == vp9_last || above1 == vp9_last || left0 == vp9_last || left1 == vp9_last );
			} else if ( above_second || left_second ) {
				int32_t single_ref = !above_second ? above0 : left0;
				int32_t first = above_second ? above0 : left0;
				int32_t second = above_second ? above1 : left1;

				context = single_ref == vp9_last ? 3 + ( first == vp9_last || second == vp9_last ) : ( first == vp9_last || second == vp9_last );
			} else {
				context = 2 * ( above0 == vp9_last ) + 2 * ( left0 == vp9_last );
			}
		}
	} else if ( above || left ) {
		const vp9_block* edge = above ? above : left;

		if ( edge->ref [ 0 ] <= 0 )
			context = 2;
		else if ( edge->ref [ 1 ] <= 0 )
			context = 4 * ( edge->ref [ 0 ] == vp9_last );
		else
			context = 1 + ( edge->ref [ 0 ] == vp9_last || edge->ref [ 1 ] == vp9_last );
	}

	int32_t first_bit = vp8_bool ( lane.bools, into.probs.single_ref [ context ] [ 0 ] );

	lane.counts.single_ref [ context ] [ 0 ] [ first_bit ]++;
	info.ref [ 1 ] = -1;

	if ( !first_bit ) {
		info.ref [ 0 ] = vp9_last;

		return;
	}

	context = 2;

	if ( above && left ) {
		bool above_intra = above->ref [ 0 ] <= 0;
		bool left_intra = left->ref [ 0 ] <= 0;

		if ( above_intra && left_intra ) {
			context = 2;
		} else if ( above_intra || left_intra ) {
			const vp9_block* edge = above_intra ? left : above;

			if ( edge->ref [ 1 ] <= 0 )
				context = edge->ref [ 0 ] == vp9_last ? 3 : 4 * ( edge->ref [ 0 ] == vp9_golden );
			else
				context = 1 + 2 * ( edge->ref [ 0 ] == vp9_golden || edge->ref [ 1 ] == vp9_golden );
		} else {
			bool above_second = above->ref [ 1 ] > 0;
			bool left_second = left->ref [ 1 ] > 0;
			int32_t above0 = above->ref [ 0 ];
			int32_t above1 = above->ref [ 1 ];
			int32_t left0 = left->ref [ 0 ];
			int32_t left1 = left->ref [ 1 ];

			if ( above_second && left_second ) {
				if ( above0 == left0 && above1 == left1 )
					context = 3 * ( above0 == vp9_golden || above1 == vp9_golden || left0 == vp9_golden || left1 == vp9_golden );
				else
					context = 2;
			} else if ( above_second || left_second ) {
				int32_t single_ref = !above_second ? above0 : left0;
				int32_t first = above_second ? above0 : left0;
				int32_t second = above_second ? above1 : left1;
				bool golden = first == vp9_golden || second == vp9_golden;

				if ( single_ref == vp9_golden )
					context = 3 + golden;
				else if ( single_ref == vp9_altref )
					context = golden;
				else
					context = 1 + 2 * golden;
			} else {
				if ( above0 == vp9_last && left0 == vp9_last ) {
					context = 3;
				} else if ( above0 == vp9_last || left0 == vp9_last ) {
					int32_t edge0 = above0 == vp9_last ? left0 : above0;

					context = 4 * ( edge0 == vp9_golden );
				} else {
					context = 2 * ( above0 == vp9_golden ) + 2 * ( left0 == vp9_golden );
				}
			}
		}
	} else if ( above || left ) {
		const vp9_block* edge = above ? above : left;

		if ( edge->ref [ 0 ] <= 0 || ( edge->ref [ 0 ] == vp9_last && edge->ref [ 1 ] <= 0 ) )
			context = 2;
		else if ( edge->ref [ 1 ] <= 0 )
			context = 4 * ( edge->ref [ 0 ] == vp9_golden );
		else
			context = 3 * ( edge->ref [ 0 ] == vp9_golden || edge->ref [ 1 ] == vp9_golden );
	}

	int32_t second_bit = vp8_bool ( lane.bools, into.probs.single_ref [ context ] [ 1 ] );

	lane.counts.single_ref [ context ] [ 1 ] [ second_bit ]++;
	info.ref [ 0 ] = static_cast < int8_t > ( second_bit ? vp9_altref : vp9_golden );
}

bool media::vp9_inside ( const vp9_decoder& with, vp9_lane& lane, int32_t mi_row, int32_t mi_col, int32_t row, int32_t col ) {
	return !( mi_row + row < 0 || mi_col + col < lane.tile.col_start || mi_row + row >= with.mi_rows || mi_col + col >= lane.tile.col_end );
}

media::vp9_mv media::vp9_clamp_ref ( const vp9_decoder& with, vp9_mv mv, const vp9_block& info, int32_t mi_row, int32_t mi_col, int32_t border ) {
	int32_t to_left = -( mi_col * 64 );
	int32_t to_right = ( with.mi_cols - vp9_wide_8x8 [ info.size ] - mi_col ) * 64;
	int32_t to_top = -( mi_row * 64 );
	int32_t to_bottom = ( with.mi_rows - vp9_high_8x8 [ info.size ] - mi_row ) * 64;
	int32_t col = mv.col;
	int32_t row = mv.row;

	col = col < to_left - border ? to_left - border : col > to_right + border ? to_right + border : col;
	row = row < to_top - border ? to_top - border : row > to_bottom + border ? to_bottom + border : row;
	mv.col = static_cast < int16_t > ( col );
	mv.row = static_cast < int16_t > ( row );

	return mv;
}

void media::vp9_lower_precision ( vp9_mv& mv, bool allow_hp ) {
	int32_t row_size = mv.row < 0 ? -mv.row : mv.row;
	int32_t col_size = mv.col < 0 ? -mv.col : mv.col;
	bool hp = allow_hp && ( row_size >> 3 ) < 8 && ( col_size >> 3 ) < 8;

	if ( hp )
		return;

	if ( mv.row & 1 )
		mv.row = static_cast < int16_t > ( mv.row + ( mv.row > 0 ? -1 : 1 ) );

	if ( mv.col & 1 )
		mv.col = static_cast < int16_t > ( mv.col + ( mv.col > 0 ? -1 : 1 ) );
}

bool media::vp9_add_ref ( vp9_mv mv, vp9_mv* list, int32_t& count, bool early ) {
	if ( count ) {
		if ( mv.row != list [ 0 ].row || mv.col != list [ 0 ].col ) {
			list [ count++ ] = mv;

			return true;
		}

		return false;
	}

	list [ count++ ] = mv;

	return early;
}

media::vp9_mv media::vp9_flip ( vp9_mv mv, bool flip ) {
	if ( flip ) {
		mv.row = static_cast < int16_t > ( -mv.row );
		mv.col = static_cast < int16_t > ( -mv.col );
	}

	return mv;
}

int32_t media::vp9_find_refs ( const vp9_decoder& with, vp9_lane& lane, const vp9_block& info, int32_t mode, int32_t frame, int32_t mi_row, int32_t mi_col, int32_t block, vp9_mv* list ) {
	const int8_t ( *spots ) [ 2 ] = vp9_reference_spots [ info.size ];
	const vp9_motion* previous = with.use_prev_motion ? &with.pool [ with.prev_frame ].motion [ mi_row * with.mi_cols + mi_col ] : nullptr;
	bool early = mode != vp9_near;
	bool different = false;
	bool done = false;
	int32_t count = 0;
	int32_t i = 0;

	list [ 0 ] = vp9_mv ( );
	list [ 1 ] = vp9_mv ( );

	if ( block >= 0 ) {
		for ( ; i < 2 && !done; i++ ) {
			if ( !vp9_inside ( with, lane, mi_row, mi_col, spots [ i ] [ 0 ], spots [ i ] [ 1 ] ) )
				continue;

			const vp9_block& candidate = with.blocks [ with.grid [ ( mi_row + spots [ i ] [ 0 ] ) * with.mi_cols + mi_col + spots [ i ] [ 1 ] ] ];
			int32_t sub = vp9_sub_column [ block ] [ spots [ i ] [ 1 ] == 0 ? 1 : 0 ];

			different = true;

			if ( candidate.ref [ 0 ] == frame )
				done = vp9_add_ref ( candidate.size < 3 ? candidate.sub_mvs [ sub ] [ 0 ] : candidate.mv [ 0 ], list, count, early );
			else if ( candidate.ref [ 1 ] == frame )
				done = vp9_add_ref ( candidate.size < 3 ? candidate.sub_mvs [ sub ] [ 1 ] : candidate.mv [ 1 ], list, count, early );
		}

		i = 2;
	}

	for ( ; i < 8 && !done; i++ ) {
		if ( !vp9_inside ( with, lane, mi_row, mi_col, spots [ i ] [ 0 ], spots [ i ] [ 1 ] ) )
			continue;

		const vp9_block& candidate = with.blocks [ with.grid [ ( mi_row + spots [ i ] [ 0 ] ) * with.mi_cols + mi_col + spots [ i ] [ 1 ] ] ];

		different = true;

		if ( candidate.ref [ 0 ] == frame )
			done = vp9_add_ref ( candidate.mv [ 0 ], list, count, early );
		else if ( candidate.ref [ 1 ] == frame )
			done = vp9_add_ref ( candidate.mv [ 1 ], list, count, early );
	}

	if ( !done && previous ) {
		if ( previous->ref [ 0 ] == frame )
			done = vp9_add_ref ( previous->mv [ 0 ], list, count, early );
		else if ( previous->ref [ 1 ] == frame )
			done = vp9_add_ref ( previous->mv [ 1 ], list, count, early );
	}

	if ( !done && different ) {
		for ( i = 0; i < 8 && !done; i++ ) {
			if ( !vp9_inside ( with, lane, mi_row, mi_col, spots [ i ] [ 0 ], spots [ i ] [ 1 ] ) )
				continue;

			const vp9_block& candidate = with.blocks [ with.grid [ ( mi_row + spots [ i ] [ 0 ] ) * with.mi_cols + mi_col + spots [ i ] [ 1 ] ] ];

			if ( candidate.ref [ 0 ] <= 0 )
				continue;

			if ( candidate.ref [ 0 ] != frame )
				done = vp9_add_ref ( vp9_flip ( candidate.mv [ 0 ], with.sign_bias [ candidate.ref [ 0 ] ] != with.sign_bias [ frame ] ), list, count, early );

			if ( !done && candidate.ref [ 1 ] > 0 && candidate.ref [ 1 ] != frame && ( candidate.mv [ 1 ].row != candidate.mv [ 0 ].row || candidate.mv [ 1 ].col != candidate.mv [ 0 ].col ) )
				done = vp9_add_ref ( vp9_flip ( candidate.mv [ 1 ], with.sign_bias [ candidate.ref [ 1 ] ] != with.sign_bias [ frame ] ), list, count, early );
		}
	}

	if ( !done && previous ) {
		if ( previous->ref [ 0 ] != frame && previous->ref [ 0 ] > 0 )
			done = vp9_add_ref ( vp9_flip ( previous->mv [ 0 ], with.sign_bias [ previous->ref [ 0 ] ] != with.sign_bias [ frame ] ), list, count, early );

		if ( !done && previous->ref [ 1 ] > 0 && previous->ref [ 1 ] != frame && ( previous->mv [ 1 ].row != previous->mv [ 0 ].row || previous->mv [ 1 ].col != previous->mv [ 0 ].col ) )
			done = vp9_add_ref ( vp9_flip ( previous->mv [ 1 ], with.sign_bias [ previous->ref [ 1 ] ] != with.sign_bias [ frame ] ), list, count, early );
	}

	if ( !done )
		count = mode == vp9_near ? 2 : 1;

	for ( i = 0; i < count; i++ )
		list [ i ] = vp9_clamp_ref ( with, list [ i ], info, mi_row, mi_col, 128 );

	return count;
}

media::vp9_mv media::vp9_sub_best ( const vp9_decoder& with, vp9_lane& lane, const vp9_block& info, int32_t mode, int32_t block, int32_t ref, int32_t mi_row, int32_t mi_col ) {
	vp9_mv list [ 2 ];
	vp9_mv best;
	int32_t frame = info.ref [ ref ];

	if ( block == 0 ) {
		int32_t count = vp9_find_refs ( with, lane, info, mode, frame, mi_row, mi_col, block, list );

		return list [ count - 1 ];
	}

	if ( block == 1 || block == 2 ) {
		if ( mode == vp9_nearest )
			return info.sub_mvs [ 0 ] [ ref ];

		vp9_find_refs ( with, lane, info, mode, frame, mi_row, mi_col, block, list );

		for ( int32_t n = 0; n < 2; n++ )
			if ( info.sub_mvs [ 0 ] [ ref ].row != list [ n ].row || info.sub_mvs [ 0 ] [ ref ].col != list [ n ].col )
				return list [ n ];

		return best;
	}

	if ( mode == vp9_nearest )
		return info.sub_mvs [ 2 ] [ ref ];

	const vp9_mv& two = info.sub_mvs [ 2 ] [ ref ];

	if ( two.row != info.sub_mvs [ 1 ] [ ref ].row || two.col != info.sub_mvs [ 1 ] [ ref ].col )
		return info.sub_mvs [ 1 ] [ ref ];

	if ( two.row != info.sub_mvs [ 0 ] [ ref ].row || two.col != info.sub_mvs [ 0 ] [ ref ].col )
		return info.sub_mvs [ 0 ] [ ref ];

	vp9_find_refs ( with, lane, info, mode, frame, mi_row, mi_col, block, list );

	for ( int32_t n = 0; n < 2; n++ )
		if ( two.row != list [ n ].row || two.col != list [ n ].col )
			return list [ n ];

	return best;
}

bool media::vp9_read_inter_block ( vp9_decoder& into, vp9_lane& lane, vp9_block& info, int32_t mi_row, int32_t mi_col, const vp9_block* above, const vp9_block* left ) {
	const int8_t ( *spots ) [ 2 ] = vp9_reference_spots [ info.size ];
	bool fine = true;

	vp9_read_refs ( into, lane, info, above, left );

	bool compound = info.ref [ 1 ] > 0;
	int32_t counter = 0;

	for ( int32_t i = 0; i < 2; i++ )
		if ( vp9_inside ( into, lane, mi_row, mi_col, spots [ i ] [ 0 ], spots [ i ] [ 1 ] ) )
			counter += vp9_mode_counter [ into.blocks [ into.grid [ ( mi_row + spots [ i ] [ 0 ] ) * into.mi_cols + mi_col + spots [ i ] [ 1 ] ] ].mode ];

	int32_t context = vp9_counter_context [ counter ];

	if ( into.segments.enabled && into.segments.feature [ info.segment ] [ 3 ] ) {
		info.mode = vp9_zero;

		if ( info.size < 3 )
			return false;
	} else if ( info.size >= 3 ) {
		int32_t offset = vp8_tree ( lane.bools, vp9_inter_tree, into.probs.inter_mode [ context ] );

		lane.counts.inter_mode [ context ] [ offset ]++;
		info.mode = static_cast < uint8_t > ( vp9_nearest + offset );
	}

	if ( into.interp == vp9_switchable ) {
		int32_t left_type = left ? left->filter : 3;
		int32_t above_type = above ? above->filter : 3;
		int32_t filter_context = left_type == above_type ? left_type : left_type == 3 ? above_type : above_type == 3 ? left_type : 3;
		int32_t filter = vp8_tree ( lane.bools, vp9_interp_tree, into.probs.interp [ filter_context ] );

		lane.counts.interp [ filter_context ] [ filter ]++;
		info.filter = static_cast < uint8_t > ( filter );
	} else {
		info.filter = static_cast < uint8_t > ( into.interp );
	}

	vp9_mv best [ 2 ];

	if ( info.size < 3 ) {
		int32_t across = info.size == 2 ? 2 : 1;
		int32_t down = info.size == 1 ? 2 : 1;
		bool searched = false;
		int32_t mode = 0;

		for ( int32_t y = 0; y < 2; y += down ) {
			for ( int32_t x = 0; x < 2; x += across ) {
				int32_t j = y * 2 + x;
				int32_t offset = vp8_tree ( lane.bools, vp9_inter_tree, into.probs.inter_mode [ context ] );
				vp9_mv near [ 2 ];

				lane.counts.inter_mode [ context ] [ offset ]++;
				mode = vp9_nearest + offset;

				if ( mode == vp9_nearest || mode == vp9_near ) {
					for ( int32_t ref = 0; ref < 1 + compound; ref++ )
						near [ ref ] = vp9_sub_best ( into, lane, info, mode, j, ref, mi_row, mi_col );
				} else if ( mode == vp9_new && !searched ) {
					for ( int32_t ref = 0; ref < 1 + compound; ref++ ) {
						vp9_mv list [ 2 ];

						vp9_find_refs ( into, lane, info, vp9_new, info.ref [ ref ], mi_row, mi_col, -1, list );
						vp9_lower_precision ( list [ 0 ], into.allow_hp );
						best [ ref ] = list [ 0 ];
					}

					searched = true;
				}

				for ( int32_t ref = 0; ref < 1 + compound; ref++ ) {
					vp9_mv& into_mv = info.sub_mvs [ j ] [ ref ];

					if ( mode == vp9_new )
						fine = vp9_read_mv ( into, lane, into_mv, best [ ref ] ) && fine;
					else if ( mode == vp9_zero )
						into_mv = vp9_mv ( );
					else
						into_mv = near [ ref ];
				}

				if ( down == 2 ) {
					info.sub_mvs [ j + 2 ] [ 0 ] = info.sub_mvs [ j ] [ 0 ];
					info.sub_mvs [ j + 2 ] [ 1 ] = info.sub_mvs [ j ] [ 1 ];
				}

				if ( across == 2 ) {
					info.sub_mvs [ j + 1 ] [ 0 ] = info.sub_mvs [ j ] [ 0 ];
					info.sub_mvs [ j + 1 ] [ 1 ] = info.sub_mvs [ j ] [ 1 ];
				}
			}
		}

		info.mode = static_cast < uint8_t > ( mode );
		info.mv [ 0 ] = info.sub_mvs [ 3 ] [ 0 ];
		info.mv [ 1 ] = info.sub_mvs [ 3 ] [ 1 ];

		return fine;
	}

	if ( info.mode != vp9_zero ) {
		for ( int32_t ref = 0; ref < 1 + compound; ref++ ) {
			vp9_mv list [ 2 ];
			int32_t count = vp9_find_refs ( into, lane, info, info.mode, info.ref [ ref ], mi_row, mi_col, -1, list );

			vp9_lower_precision ( list [ count - 1 ], into.allow_hp );
			best [ ref ] = list [ count - 1 ];
		}
	}

	for ( int32_t ref = 0; ref < 1 + compound; ref++ ) {
		if ( info.mode == vp9_new )
			fine = vp9_read_mv ( into, lane, info.mv [ ref ], best [ ref ] ) && fine;
		else if ( info.mode == vp9_zero )
			info.mv [ ref ] = vp9_mv ( );
		else
			info.mv [ ref ] = best [ ref ];
	}

	return fine;
}

bool media::vp9_read_modes ( vp9_decoder& into, vp9_lane& lane, vp9_block& info, int32_t mi_row, int32_t mi_col, int32_t x_mis, int32_t y_mis ) {
	const vp9_block* above = vp9_above ( into, mi_row, mi_col );
	const vp9_block* left = vp9_left ( into, lane, mi_row, mi_col );
	vp9_segmentation& segments = into.segments;
	bool intra = into.key || into.intra_only;
	bool fine = true;

	info.segment = static_cast < uint8_t > ( vp9_read_segment ( into, lane, mi_row, mi_col, x_mis, y_mis, intra, info ) );

	if ( segments.enabled && segments.feature [ info.segment ] [ 3 ] ) {
		info.skip = 1;
	} else {
		int32_t context = ( above ? above->skip : 0 ) + ( left ? left->skip : 0 );

		info.skip = static_cast < uint8_t > ( vp8_bool ( lane.bools, into.probs.skip [ context ] ) );
		lane.counts.skip [ context ] [ info.skip ]++;
	}

	if ( intra ) {
		info.tx = static_cast < uint8_t > ( vp9_read_tx ( into, lane, info, above, left, true ) );
		info.ref [ 0 ] = vp9_intra;
		info.ref [ 1 ] = -1;
		vp9_read_intra_frame ( into, lane, info, above, left );

		return true;
	}

	bool inter = false;

	if ( segments.enabled && segments.feature [ info.segment ] [ 2 ] ) {
		inter = segments.data [ info.segment ] [ 2 ] != vp9_intra;
	} else {
		int32_t context = 0;

		if ( above && left ) {
			bool above_intra = above->ref [ 0 ] <= 0;
			bool left_intra = left->ref [ 0 ] <= 0;

			context = left_intra && above_intra ? 3 : ( left_intra || above_intra ) ? 1 : 0;
		} else if ( above || left ) {
			context = 2 * ( ( above ? above : left )->ref [ 0 ] <= 0 );
		}

		inter = vp8_bool ( lane.bools, into.probs.is_inter [ context ] ) != 0;
		lane.counts.is_inter [ context ] [ inter ]++;
	}

	info.tx = static_cast < uint8_t > ( vp9_read_tx ( into, lane, info, above, left, !info.skip || !inter ) );

	if ( inter )
		fine = vp9_read_inter_block ( into, lane, info, mi_row, mi_col, above, left );
	else
		vp9_read_intra_block ( into, lane, info );

	vp9_motion* field = into.pool [ into.current ].motion.data ( ) + mi_row * into.mi_cols + mi_col;

	for ( int32_t y = 0; y < y_mis; y++ ) {
		for ( int32_t x = 0; x < x_mis; x++ ) {
			vp9_motion& spot = field [ y * into.mi_cols + x ];

			spot.ref [ 0 ] = info.ref [ 0 ];
			spot.ref [ 1 ] = info.ref [ 1 ];
			spot.mv [ 0 ] = info.mv [ 0 ];
			spot.mv [ 1 ] = info.mv [ 1 ];
		}
	}

	return fine;
}