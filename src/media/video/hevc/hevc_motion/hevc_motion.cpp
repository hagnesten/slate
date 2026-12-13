#include "media/video/hevc/hevc_motion/hevc_motion.h"
#include "media/video/hevc/hevc_intra/hevc_intra.h"
#include "media/video/hevc/hevc_inter/hevc_inter.h"
#include "media/video/hevc/hevc_cabac/hevc_cabac.h"
#include "media/video/hevc/hevc_tables/hevc_tables.h"
#include "base/math/math.h"

const media::hevc_motion& media::hevc_motion_at ( const hevc_picture& picture, int32_t x, int32_t y ) {
	return picture.motion [ ( y >> 2 ) * picture.motion_stride + ( x >> 2 ) ];
}

bool media::hevc_block_available ( const hevc_decoder& decoder, const hevc_place& place, int32_t nx, int32_t ny ) {
	bool same = place.cu_x <= nx && nx < place.cu_x + place.cu_size && place.cu_y <= ny && ny < place.cu_y + place.cu_size;
	bool available = false;

	if ( !same )
		available = hevc_available ( decoder, place.x, place.y, nx, ny );
	else
		available = !( ( place.width << 1 ) == place.cu_size && ( place.height << 1 ) == place.cu_size && place.index == 1 && place.cu_y + place.height <= ny && place.cu_x + place.width > nx );

	if ( available && ( hevc_cell_at ( decoder, nx, ny ).flags & hevc_cell_intra ) )
		available = false;

	return available;
}

bool media::hevc_same_motion ( const hevc_motion& a, const hevc_motion& b ) {
	for ( int32_t list = 0; list < 2; list++ ) {
		if ( a.ref [ list ] != b.ref [ list ] )
			return false;

		if ( a.ref [ list ] >= 0 && ( a.mv [ list ] [ 0 ] != b.mv [ list ] [ 0 ] || a.mv [ list ] [ 1 ] != b.mv [ list ] [ 1 ] ) )
			return false;
	}

	return true;
}

int32_t media::hevc_scale_mv ( int32_t mv, int32_t td, int32_t tb ) {
	td = base::clamp ( td, -128, 127 );
	tb = base::clamp ( tb, -128, 127 );

	if ( td == 0 )
		return mv;

	int32_t tx = ( 16384 + ( ( td < 0 ? -td : td ) >> 1 ) ) / td;
	int32_t factor = base::clamp ( ( tb * tx + 32 ) >> 6, -4096, 4095 );
	int32_t product = factor * mv;
	int32_t magnitude = ( ( product < 0 ? -product : product ) + 127 ) >> 8;

	return base::clamp ( product < 0 ? -magnitude : magnitude, -32768, 32767 );
}

bool media::hevc_temporal ( const hevc_decoder& decoder, const hevc_place& place, int32_t list, int32_t ref, int32_t* mv ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_slice& slice = decoder.slice;

	if ( !slice.temporal_mvp )
		return false;

	int32_t source = slice.type == hevc_slice_b && !slice.collocated_l0 ? 1 : 0;
	const hevc_picture& column = decoder.pool [ slice.list [ source ] [ slice.collocated_ref ] ];
	int32_t spots [ 2 ] [ 2 ] = { { place.x + place.width, place.y + place.height }, { place.x + ( place.width >> 1 ), place.y + ( place.height >> 1 ) } };

	for ( int32_t k = 0; k < 2; k++ ) {
		int32_t px = spots [ k ] [ 0 ];
		int32_t py = spots [ k ] [ 1 ];

		if ( k == 0 && ( ( place.y >> sps.log2_ctb ) != ( py >> sps.log2_ctb ) || py >= sps.height || px >= sps.width ) )
			continue;

		const hevc_motion& found = hevc_motion_at ( column, ( px >> 4 ) << 4, ( py >> 4 ) << 4 );

		if ( found.ref [ 0 ] < 0 && found.ref [ 1 ] < 0 )
			continue;

		int32_t pick = 0;

		if ( found.ref [ 0 ] < 0 )
			pick = 1;
		else if ( found.ref [ 1 ] < 0 )
			pick = 0;
		else
			pick = decoder.no_backward ? list : ( slice.collocated_l0 ? 1 : 0 );

		bool current_long = slice.list_long [ list ] [ ref ];

		if ( found.long_term [ pick ] != current_long )
			continue;

		int32_t column_diff = column.poc - found.poc [ pick ];
		int32_t current_diff = decoder.poc - slice.list_poc [ list ] [ ref ];

		for ( int32_t i = 0; i < 2; i++ )
			mv [ i ] = current_long || column_diff == current_diff ? found.mv [ pick ] [ i ] : hevc_scale_mv ( found.mv [ pick ] [ i ], column_diff, current_diff );

		return true;
	}

	return false;
}

void media::hevc_merge ( const hevc_decoder& decoder, const hevc_place& original, int32_t index, hevc_motion& out ) {
	const hevc_slice& slice = decoder.slice;
	const hevc_pps& pps = *decoder.pps;
	const hevc_picture& picture = decoder.pool [ decoder.current ];
	hevc_place place = original;

	if ( pps.merge_level > 2 && place.cu_size == 8 ) {
		place.x = place.cu_x;
		place.y = place.cu_y;
		place.width = 8;
		place.height = 8;
		place.index = 0;
		place.part = 0;
	}

	hevc_motion list [ 5 ];
	int32_t count = 0;
	int32_t level = pps.merge_level;
	int32_t x = place.x;
	int32_t y = place.y;
	int32_t w = place.width;
	int32_t h = place.height;
	int32_t spots [ 5 ] [ 2 ] = { { x - 1, y + h - 1 }, { x + w - 1, y - 1 }, { x + w, y - 1 }, { x - 1, y + h }, { x - 1, y - 1 } };
	bool usable [ 5 ] = { };
	hevc_motion near [ 5 ];

	for ( int32_t k = 0; k < 5; k++ ) {
		int32_t nx = spots [ k ] [ 0 ];
		int32_t ny = spots [ k ] [ 1 ];

		if ( ( x >> level ) == ( nx >> level ) && ( y >> level ) == ( ny >> level ) )
			continue;

		if ( k == 0 && place.index == 1 && ( place.part == 2 || place.part == 6 || place.part == 7 ) )
			continue;

		if ( k == 1 && place.index == 1 && ( place.part == 1 || place.part == 4 || place.part == 5 ) )
			continue;

		if ( !hevc_block_available ( decoder, place, nx, ny ) )
			continue;

		usable [ k ] = true;
		near [ k ] = hevc_motion_at ( picture, nx, ny );
	}

	for ( int32_t k = 0; k < 5 && count <= index; k++ ) {
		if ( !usable [ k ] )
			continue;

		if ( k == 1 && usable [ 0 ] && hevc_same_motion ( near [ 0 ], near [ 1 ] ) )
			continue;

		if ( k == 2 && usable [ 1 ] && hevc_same_motion ( near [ 1 ], near [ 2 ] ) )
			continue;

		if ( k == 3 && usable [ 0 ] && hevc_same_motion ( near [ 0 ], near [ 3 ] ) )
			continue;

		if ( k == 4 && ( ( usable [ 0 ] && hevc_same_motion ( near [ 0 ], near [ 4 ] ) ) || ( usable [ 1 ] && hevc_same_motion ( near [ 1 ], near [ 4 ] ) ) || count == 4 ) )
			continue;

		list [ count++ ] = near [ k ];
	}

	if ( count <= index && count < slice.max_merge ) {
		hevc_motion temporal;
		int32_t mv [ 2 ] = { };

		if ( hevc_temporal ( decoder, place, 0, 0, mv ) ) {
			temporal.ref [ 0 ] = 0;
			temporal.mv [ 0 ] [ 0 ] = static_cast < int16_t > ( mv [ 0 ] );
			temporal.mv [ 0 ] [ 1 ] = static_cast < int16_t > ( mv [ 1 ] );
		}

		if ( slice.type == hevc_slice_b && hevc_temporal ( decoder, place, 1, 0, mv ) ) {
			temporal.ref [ 1 ] = 0;
			temporal.mv [ 1 ] [ 0 ] = static_cast < int16_t > ( mv [ 0 ] );
			temporal.mv [ 1 ] [ 1 ] = static_cast < int16_t > ( mv [ 1 ] );
		}

		if ( temporal.ref [ 0 ] >= 0 || temporal.ref [ 1 ] >= 0 )
			list [ count++ ] = temporal;
	}

	int32_t original_count = count;

	if ( slice.type == hevc_slice_b && count > 1 && count < slice.max_merge && count <= index ) {
		for ( int32_t combination = 0; combination < original_count * ( original_count - 1 ) && count < slice.max_merge; combination++ ) {
			const hevc_motion& first = list [ hevc_combined_candidates [ combination ] [ 0 ] ];
			const hevc_motion& second = list [ hevc_combined_candidates [ combination ] [ 1 ] ];

			if ( first.ref [ 0 ] < 0 || second.ref [ 1 ] < 0 )
				continue;

			bool differ = slice.list [ 0 ] [ first.ref [ 0 ] ] != slice.list [ 1 ] [ second.ref [ 1 ] ] || first.mv [ 0 ] [ 0 ] != second.mv [ 1 ] [ 0 ] || first.mv [ 0 ] [ 1 ] != second.mv [ 1 ] [ 1 ];

			if ( !differ )
				continue;

			hevc_motion made;

			made.ref [ 0 ] = first.ref [ 0 ];
			made.mv [ 0 ] [ 0 ] = first.mv [ 0 ] [ 0 ];
			made.mv [ 0 ] [ 1 ] = first.mv [ 0 ] [ 1 ];
			made.ref [ 1 ] = second.ref [ 1 ];
			made.mv [ 1 ] [ 0 ] = second.mv [ 1 ] [ 0 ];
			made.mv [ 1 ] [ 1 ] = second.mv [ 1 ] [ 1 ];
			list [ count++ ] = made;
		}
	}

	int32_t references = slice.type == hevc_slice_p ? slice.refs [ 0 ] : base::least ( slice.refs [ 0 ], slice.refs [ 1 ] );
	int32_t zero = 0;

	while ( count <= index && count < 5 ) {
		hevc_motion made;
		int32_t ref = zero < references ? zero : 0;

		made.ref [ 0 ] = static_cast < int8_t > ( ref );

		if ( slice.type == hevc_slice_b )
			made.ref [ 1 ] = static_cast < int8_t > ( ref );

		list [ count++ ] = made;
		zero++;
	}

	out = list [ index ];

	if ( out.ref [ 0 ] >= 0 && out.ref [ 1 ] >= 0 && original.width + original.height == 12 )
		out.ref [ 1 ] = -1;
}

bool media::hevc_spatial_pick ( const hevc_decoder& decoder, const hevc_motion& near, int32_t list, int32_t ref, bool scaled, int32_t* mv ) {
	const hevc_slice& slice = decoder.slice;
	int32_t target_poc = slice.list_poc [ list ] [ ref ];
	bool target_long = slice.list_long [ list ] [ ref ];

	for ( int32_t k = 0; k < 2; k++ ) {
		int32_t use = k == 0 ? list : 1 - list;

		if ( near.ref [ use ] < 0 )
			continue;

		if ( !scaled ) {
			if ( near.poc [ use ] == target_poc && near.long_term [ use ] == target_long ) {
				mv [ 0 ] = near.mv [ use ] [ 0 ];
				mv [ 1 ] = near.mv [ use ] [ 1 ];

				return true;
			}

			continue;
		}

		if ( near.long_term [ use ] != target_long )
			continue;

		mv [ 0 ] = near.mv [ use ] [ 0 ];
		mv [ 1 ] = near.mv [ use ] [ 1 ];

		if ( !near.long_term [ use ] && !target_long && near.poc [ use ] != target_poc ) {
			int32_t td = decoder.poc - near.poc [ use ];
			int32_t tb = decoder.poc - target_poc;

			mv [ 0 ] = hevc_scale_mv ( mv [ 0 ], td, tb );
			mv [ 1 ] = hevc_scale_mv ( mv [ 1 ], td, tb );
		}

		return true;
	}

	return false;
}

void media::hevc_amvp ( const hevc_decoder& decoder, const hevc_place& place, int32_t list, int32_t ref, int32_t flag, int32_t* mv ) {
	const hevc_picture& picture = decoder.pool [ decoder.current ];
	int32_t x = place.x;
	int32_t y = place.y;
	int32_t w = place.width;
	int32_t h = place.height;
	int32_t a_spots [ 2 ] [ 2 ] = { { x - 1, y + h }, { x - 1, y + h - 1 } };
	int32_t b_spots [ 3 ] [ 2 ] = { { x + w, y - 1 }, { x + w - 1, y - 1 }, { x - 1, y - 1 } };
	bool a_available [ 2 ] = { };
	bool b_available [ 3 ] = { };
	hevc_motion a_motion [ 2 ];
	hevc_motion b_motion [ 3 ];

	for ( int32_t k = 0; k < 2; k++ ) {
		a_available [ k ] = hevc_block_available ( decoder, place, a_spots [ k ] [ 0 ], a_spots [ k ] [ 1 ] );

		if ( a_available [ k ] )
			a_motion [ k ] = hevc_motion_at ( picture, a_spots [ k ] [ 0 ], a_spots [ k ] [ 1 ] );
	}

	for ( int32_t k = 0; k < 3; k++ ) {
		b_available [ k ] = hevc_block_available ( decoder, place, b_spots [ k ] [ 0 ], b_spots [ k ] [ 1 ] );

		if ( b_available [ k ] )
			b_motion [ k ] = hevc_motion_at ( picture, b_spots [ k ] [ 0 ], b_spots [ k ] [ 1 ] );
	}

	bool scaled_flag = a_available [ 0 ] || a_available [ 1 ];
	bool have_a = false;
	bool have_b = false;
	int32_t mv_a [ 2 ] = { };
	int32_t mv_b [ 2 ] = { };

	for ( int32_t k = 0; k < 2 && !have_a; k++ )
		if ( a_available [ k ] )
			have_a = hevc_spatial_pick ( decoder, a_motion [ k ], list, ref, false, mv_a );

	for ( int32_t k = 0; k < 2 && !have_a; k++ )
		if ( a_available [ k ] )
			have_a = hevc_spatial_pick ( decoder, a_motion [ k ], list, ref, true, mv_a );

	for ( int32_t k = 0; k < 3 && !have_b; k++ )
		if ( b_available [ k ] )
			have_b = hevc_spatial_pick ( decoder, b_motion [ k ], list, ref, false, mv_b );

	if ( !scaled_flag && have_b ) {
		have_a = true;
		mv_a [ 0 ] = mv_b [ 0 ];
		mv_a [ 1 ] = mv_b [ 1 ];
	}

	if ( !scaled_flag ) {
		have_b = false;

		for ( int32_t k = 0; k < 3 && !have_b; k++ )
			if ( b_available [ k ] )
				have_b = hevc_spatial_pick ( decoder, b_motion [ k ], list, ref, true, mv_b );
	}

	int32_t candidates [ 3 ] [ 2 ] = { };
	int32_t count = 0;

	if ( have_a ) {
		candidates [ count ] [ 0 ] = mv_a [ 0 ];
		candidates [ count++ ] [ 1 ] = mv_a [ 1 ];
	}

	if ( have_b && !( have_a && mv_a [ 0 ] == mv_b [ 0 ] && mv_a [ 1 ] == mv_b [ 1 ] ) ) {
		candidates [ count ] [ 0 ] = mv_b [ 0 ];
		candidates [ count++ ] [ 1 ] = mv_b [ 1 ];
	}

	if ( count < 2 ) {
		int32_t mv_col [ 2 ] = { };

		if ( hevc_temporal ( decoder, place, list, ref, mv_col ) ) {
			candidates [ count ] [ 0 ] = mv_col [ 0 ];
			candidates [ count++ ] [ 1 ] = mv_col [ 1 ];
		}
	}

	while ( count < 2 ) {
		candidates [ count ] [ 0 ] = 0;
		candidates [ count++ ] [ 1 ] = 0;
	}

	mv [ 0 ] = candidates [ flag ] [ 0 ];
	mv [ 1 ] = candidates [ flag ] [ 1 ];
}

void media::hevc_store_motion ( hevc_decoder& decoder, int32_t x, int32_t y, int32_t width, int32_t height, const hevc_motion& motion ) {
	hevc_picture& picture = decoder.pool [ decoder.current ];

	for ( int32_t j = y; j < y + height; j += 4 )
		for ( int32_t i = x; i < x + width; i += 4 )
			picture.motion [ ( j >> 2 ) * picture.motion_stride + ( i >> 2 ) ] = motion;
}

bool media::hevc_prediction_unit ( hevc_decoder& decoder, hevc_unit& unit, int32_t x, int32_t y, int32_t width, int32_t height, int32_t index, bool& merged ) {
	const hevc_slice& slice = decoder.slice;
	hevc_place place;
	hevc_motion motion;

	place.cu_x = unit.x;
	place.cu_y = unit.y;
	place.cu_size = 1 << unit.log2;
	place.x = x;
	place.y = y;
	place.width = width;
	place.height = height;
	place.part = unit.part;
	place.index = index;
	merged = unit.skip;

	if ( !unit.skip )
		merged = hevc_bin ( decoder, hevc_merge_flag ) != 0;

	if ( merged ) {
		int32_t pick = hevc_read_merge_index ( decoder );

		hevc_merge ( decoder, place, pick, motion );
	} else {
		int32_t direction = 0;
		int32_t refs [ 2 ] = { -1, -1 };
		int32_t mvd [ 2 ] [ 2 ] = { };
		int32_t flags [ 2 ] = { };

		if ( slice.type == hevc_slice_b )
			direction = hevc_read_inter_dir ( decoder, width, height, hevc_cell_at ( decoder, unit.x, unit.y ).depth );

		if ( direction != 1 ) {
			refs [ 0 ] = slice.refs [ 0 ] > 1 ? hevc_read_ref_index ( decoder, slice.refs [ 0 ] ) : 0;
			hevc_read_mvd ( decoder, mvd [ 0 ] );
			flags [ 0 ] = static_cast < int32_t > ( hevc_bin ( decoder, hevc_mvp_flag ) );
		}

		if ( direction != 0 ) {
			refs [ 1 ] = slice.refs [ 1 ] > 1 ? hevc_read_ref_index ( decoder, slice.refs [ 1 ] ) : 0;

			if ( slice.mvd_l1_zero && direction == 2 ) {
				mvd [ 1 ] [ 0 ] = 0;
				mvd [ 1 ] [ 1 ] = 0;
			} else {
				hevc_read_mvd ( decoder, mvd [ 1 ] );
			}

			flags [ 1 ] = static_cast < int32_t > ( hevc_bin ( decoder, hevc_mvp_flag ) );
		}

		for ( int32_t list = 0; list < 2; list++ ) {
			if ( refs [ list ] < 0 )
				continue;

			int32_t predictor [ 2 ] = { };

			hevc_amvp ( decoder, place, list, refs [ list ], flags [ list ], predictor );
			motion.ref [ list ] = static_cast < int8_t > ( refs [ list ] );

			for ( int32_t i = 0; i < 2; i++ )
				motion.mv [ list ] [ i ] = static_cast < int16_t > ( static_cast < uint16_t > ( predictor [ i ] + mvd [ list ] [ i ] ) );
		}
	}

	for ( int32_t list = 0; list < 2; list++ ) {
		if ( motion.ref [ list ] < 0 )
			continue;

		if ( motion.ref [ list ] >= slice.refs [ list ] ) {
			decoder.corrupt = true;

			return false;
		}

		motion.poc [ list ] = slice.list_poc [ list ] [ motion.ref [ list ] ];
		motion.long_term [ list ] = slice.list_long [ list ] [ motion.ref [ list ] ];
	}

	hevc_store_motion ( decoder, x, y, width, height, motion );
	hevc_inter_predict ( decoder, x, y, width, height, motion );

	return !decoder.corrupt;
}