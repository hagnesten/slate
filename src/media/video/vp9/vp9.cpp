#include "media/video/vp9/vp9.h"
#include "media/video/vp9_tables/vp9_tables.h"
#include "media/video/vp9_lookup/vp9_lookup.h"
#include "media/video/vp9_probs/vp9_probs.h"
#include "media/video/vp9_modes/vp9_modes.h"
#include "media/video/vp9_tokens/vp9_tokens.h"
#include "media/video/vp9_transform/vp9_transform.h"
#include "media/video/vp9_intra/vp9_intra.h"
#include "media/video/vp9_inter/vp9_inter.h"
#include "media/video/vp9_loop/vp9_loop.h"
#include "base/memory/memory.h"
#include "host/threads/threads.h"

uint32_t media::vp9_read_bits ( vp9_bits& from, int32_t count ) {
	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {
		int64_t byte = from.position >> 3;
		uint32_t bit = byte < from.size ? ( from.data [ byte ] >> ( 7 - ( from.position & 7 ) ) ) & 1u : 0u;

		value = ( value << 1 ) | bit;
		from.position++;
	}

	return value;
}

int32_t media::vp9_read_signed ( vp9_bits& from, int32_t count ) {
	int32_t value = static_cast < int32_t > ( vp9_read_bits ( from, count ) );

	return vp9_read_bits ( from, 1 ) ? -value : value;
}

bool media::vp9_color_config ( vp9_decoder& into, vp9_bits& from ) {
	into.depth = into.profile >= 2 ? ( vp9_read_bits ( from, 1 ) ? 12 : 10 ) : 8;
	into.color_space = static_cast < int32_t > ( vp9_read_bits ( from, 3 ) );

	if ( into.color_space != 7 ) {
		into.color_range = static_cast < int32_t > ( vp9_read_bits ( from, 1 ) );

		if ( into.profile == 1 || into.profile == 3 ) {
			into.ss_x = static_cast < int32_t > ( vp9_read_bits ( from, 1 ) );
			into.ss_y = static_cast < int32_t > ( vp9_read_bits ( from, 1 ) );

			if ( ( into.ss_x == 1 && into.ss_y == 1 ) || vp9_read_bits ( from, 1 ) )
				return false;
		} else {
			into.ss_x = 1;
			into.ss_y = 1;
		}

		return true;
	}

	into.color_range = 1;

	if ( into.profile != 1 && into.profile != 3 )
		return false;

	into.ss_x = 0;
	into.ss_y = 0;

	return vp9_read_bits ( from, 1 ) == 0;
}

void media::vp9_frame_make ( vp9_frame& into, const vp9_decoder& with ) {
	int32_t wide = with.sb_cols * 64;
	int32_t high = with.sb_rows * 64;

	into.width = with.width;
	into.height = with.height;
	into.ss_x = with.ss_x;
	into.ss_y = with.ss_y;
	into.depth = with.depth;
	into.mi_cols = with.mi_cols;
	into.mi_rows = with.mi_rows;

	for ( int32_t plane = 0; plane < 3; plane++ ) {
		int32_t stride = plane ? wide >> with.ss_x : wide;
		int32_t rows = plane ? high >> with.ss_y : high;

		into.stride [ plane ] = stride;
		into.rows [ plane ] = rows;

		if ( into.planes [ plane ].count ( ) != stride * rows )
			into.planes [ plane ].resize ( stride * rows );
	}

	if ( into.motion.count ( ) != with.mi_cols * with.mi_rows )
		into.motion.resize ( with.mi_cols * with.mi_rows );
}

void media::vp9_past_independence ( vp9_decoder& into ) {
	vp9_segmentation& segments = into.segments;

	for ( int32_t i = 0; i < 8; i++ ) {
		for ( int32_t j = 0; j < 4; j++ ) {
			segments.feature [ i ] [ j ] = false;
			segments.data [ i ] [ j ] = 0;
		}
	}

	segments.absolute = false;

	for ( int32_t i = 0; i < into.segment_map.count ( ); i++ )
		into.segment_map [ i ] = 0;

	for ( int32_t i = 0; i < into.last_segment_map.count ( ); i++ )
		into.last_segment_map [ i ] = 0;

	into.ref_deltas [ 0 ] = 1;
	into.ref_deltas [ 1 ] = 0;
	into.ref_deltas [ 2 ] = -1;
	into.ref_deltas [ 3 ] = -1;
	into.mode_deltas [ 0 ] = 0;
	into.mode_deltas [ 1 ] = 0;
	vp9_probs_defaults ( into.probs );

	if ( into.key || into.error_resilient || into.reset_context == 3 ) {
		for ( int32_t i = 0; i < 4; i++ )
			into.contexts [ i ] = into.probs;
	} else if ( into.reset_context == 2 ) {
		into.contexts [ into.context_index ] = into.probs;
	}

	for ( int32_t i = 0; i < 4; i++ )
		into.sign_bias [ i ] = 0;

	into.context_index = 0;
}

bool media::vp9_uncompressed_header ( vp9_decoder& into, vp9_bits& from ) {
	into.last_key = into.key;
	into.last_intra_only = into.intra_only;

	if ( vp9_read_bits ( from, 2 ) != 2 )
		return false;

	into.profile = static_cast < int32_t > ( vp9_read_bits ( from, 1 ) );
	into.profile |= static_cast < int32_t > ( vp9_read_bits ( from, 1 ) ) << 1;

	if ( into.profile > 2 )
		into.profile += static_cast < int32_t > ( vp9_read_bits ( from, 1 ) );

	if ( into.profile > 3 )
		return false;

	into.show_existing = vp9_read_bits ( from, 1 ) != 0;

	if ( into.show_existing ) {
		int32_t slot = into.ref_map [ vp9_read_bits ( from, 3 ) ];

		if ( slot < 0 )
			return false;

		into.shown = slot;
		into.refresh = 0;
		into.filter_level = 0;
		into.show = true;

		return true;
	}

	into.key = vp9_read_bits ( from, 1 ) == 0;
	into.show = vp9_read_bits ( from, 1 ) != 0;
	into.error_resilient = vp9_read_bits ( from, 1 ) != 0;

	bool sized_by_ref = false;

	if ( into.key ) {
		if ( vp9_read_bits ( from, 24 ) != 0x498342 || !vp9_color_config ( into, from ) )
			return false;

		into.refresh = 0xFF;
	} else {
		into.intra_only = into.show ? false : vp9_read_bits ( from, 1 ) != 0;
		into.reset_context = into.error_resilient ? 0 : static_cast < int32_t > ( vp9_read_bits ( from, 2 ) );

		if ( into.intra_only ) {
			if ( vp9_read_bits ( from, 24 ) != 0x498342 )
				return false;

			if ( into.profile > 0 ) {
				if ( !vp9_color_config ( into, from ) )
					return false;
			} else {
				into.color_space = 1;
				into.color_range = 0;
				into.ss_x = 1;
				into.ss_y = 1;
				into.depth = 8;
			}

			into.refresh = static_cast < int32_t > ( vp9_read_bits ( from, 8 ) );
		} else {
			into.refresh = static_cast < int32_t > ( vp9_read_bits ( from, 8 ) );

			for ( int32_t i = 0; i < 3; i++ ) {
				into.ref_index [ i ] = static_cast < int32_t > ( vp9_read_bits ( from, 3 ) );

				if ( into.ref_map [ into.ref_index [ i ] ] < 0 )
					return false;

				into.sign_bias [ 1 + i ] = static_cast < int32_t > ( vp9_read_bits ( from, 1 ) );
			}

			for ( int32_t i = 0; i < 3 && !sized_by_ref; i++ ) {
				if ( vp9_read_bits ( from, 1 ) ) {
					const vp9_frame& reference = into.pool [ into.ref_map [ into.ref_index [ i ] ] ];

					into.width = reference.width;
					into.height = reference.height;
					sized_by_ref = true;
				}
			}
		}
	}

	if ( !sized_by_ref ) {
		into.width = static_cast < int32_t > ( vp9_read_bits ( from, 16 ) ) + 1;
		into.height = static_cast < int32_t > ( vp9_read_bits ( from, 16 ) ) + 1;
	}

	into.render_width = into.width;
	into.render_height = into.height;

	if ( vp9_read_bits ( from, 1 ) ) {
		into.render_width = static_cast < int32_t > ( vp9_read_bits ( from, 16 ) ) + 1;
		into.render_height = static_cast < int32_t > ( vp9_read_bits ( from, 16 ) ) + 1;
	}

	if ( !into.key && !into.intra_only ) {
		const int32_t filters [ 4 ] = { 1, 0, 2, 3 };

		into.allow_hp = vp9_read_bits ( from, 1 ) != 0;
		into.interp = vp9_read_bits ( from, 1 ) ? vp9_switchable : filters [ vp9_read_bits ( from, 2 ) ];
	}

	if ( static_cast < int64_t > ( into.width ) * into.height > ( 1 << 26 ) )
		return false;

	int32_t mi_cols = ( into.width + 7 ) >> 3;
	int32_t mi_rows = ( into.height + 7 ) >> 3;

	if ( mi_cols != into.mi_cols || mi_rows != into.mi_rows ) {
		into.mi_cols = mi_cols;
		into.mi_rows = mi_rows;
		into.segment_map.clear ( );
		into.segment_map.resize ( mi_cols * mi_rows );
		into.last_segment_map.clear ( );
		into.last_segment_map.resize ( mi_cols * mi_rows );
	}

	into.sb_cols = ( mi_cols + 7 ) >> 3;
	into.sb_rows = ( mi_rows + 7 ) >> 3;

	if ( !into.error_resilient ) {
		into.refresh_context = vp9_read_bits ( from, 1 ) != 0;
		into.parallel = vp9_read_bits ( from, 1 ) != 0;
	} else {
		into.refresh_context = false;
		into.parallel = true;
	}

	into.context_index = static_cast < int32_t > ( vp9_read_bits ( from, 2 ) );

	if ( into.key || into.intra_only || into.error_resilient )
		vp9_past_independence ( into );

	into.filter_level = static_cast < int32_t > ( vp9_read_bits ( from, 6 ) );
	into.sharpness = static_cast < int32_t > ( vp9_read_bits ( from, 3 ) );
	into.delta_enabled = vp9_read_bits ( from, 1 ) != 0;

	if ( into.delta_enabled && vp9_read_bits ( from, 1 ) ) {
		for ( int32_t i = 0; i < 4; i++ )
			if ( vp9_read_bits ( from, 1 ) )
				into.ref_deltas [ i ] = vp9_read_signed ( from, 6 );

		for ( int32_t i = 0; i < 2; i++ )
			if ( vp9_read_bits ( from, 1 ) )
				into.mode_deltas [ i ] = vp9_read_signed ( from, 6 );
	}

	into.base_q = static_cast < int32_t > ( vp9_read_bits ( from, 8 ) );
	into.delta_y_dc = vp9_read_bits ( from, 1 ) ? vp9_read_signed ( from, 4 ) : 0;
	into.delta_uv_dc = vp9_read_bits ( from, 1 ) ? vp9_read_signed ( from, 4 ) : 0;
	into.delta_uv_ac = vp9_read_bits ( from, 1 ) ? vp9_read_signed ( from, 4 ) : 0;
	into.lossless = into.base_q == 0 && into.delta_y_dc == 0 && into.delta_uv_dc == 0 && into.delta_uv_ac == 0;

	vp9_segmentation& segments = into.segments;

	segments.update_map = false;
	segments.update_data = false;
	segments.enabled = vp9_read_bits ( from, 1 ) != 0;

	if ( segments.enabled ) {
		segments.update_map = vp9_read_bits ( from, 1 ) != 0;

		if ( segments.update_map ) {
			for ( int32_t i = 0; i < 7; i++ )
				segments.tree [ i ] = static_cast < uint8_t > ( vp9_read_bits ( from, 1 ) ? vp9_read_bits ( from, 8 ) : 255 );

			segments.temporal = vp9_read_bits ( from, 1 ) != 0;

			for ( int32_t i = 0; i < 3; i++ )
				segments.predict [ i ] = static_cast < uint8_t > ( segments.temporal && vp9_read_bits ( from, 1 ) ? vp9_read_bits ( from, 8 ) : 255 );
		}

		segments.update_data = vp9_read_bits ( from, 1 ) != 0;

		if ( segments.update_data ) {
			segments.absolute = vp9_read_bits ( from, 1 ) != 0;

			for ( int32_t i = 0; i < 8; i++ ) {
				for ( int32_t j = 0; j < 4; j++ ) {
					int32_t data = 0;

					segments.feature [ i ] [ j ] = vp9_read_bits ( from, 1 ) != 0;

					if ( segments.feature [ i ] [ j ] ) {
						data = static_cast < int32_t > ( vp9_read_bits ( from, vp9_feature_bits [ j ] ) );
						data = data > vp9_feature_max [ j ] ? vp9_feature_max [ j ] : data;

						if ( j < 2 && vp9_read_bits ( from, 1 ) )
							data = -data;
					}

					segments.data [ i ] [ j ] = data;
				}
			}
		}
	}

	int32_t depth_index = ( into.depth - 8 ) >> 1;

	for ( int32_t i = 0; i < 8; i++ ) {
		int32_t q = into.base_q;

		if ( segments.enabled && segments.feature [ i ] [ 0 ] ) {
			q = segments.absolute ? segments.data [ i ] [ 0 ] : q + segments.data [ i ] [ 0 ];
			q = q < 0 ? 0 : q > 255 ? 255 : q;
		}

		int32_t y_dc = q + into.delta_y_dc;
		int32_t uv_dc = q + into.delta_uv_dc;
		int32_t uv_ac = q + into.delta_uv_ac;

		into.y_dequant [ i ] [ 0 ] = vp9_dc_quant [ depth_index ] [ y_dc < 0 ? 0 : y_dc > 255 ? 255 : y_dc ];
		into.y_dequant [ i ] [ 1 ] = vp9_ac_quant [ depth_index ] [ q ];
		into.uv_dequant [ i ] [ 0 ] = vp9_dc_quant [ depth_index ] [ uv_dc < 0 ? 0 : uv_dc > 255 ? 255 : uv_dc ];
		into.uv_dequant [ i ] [ 1 ] = vp9_ac_quant [ depth_index ] [ uv_ac < 0 ? 0 : uv_ac > 255 ? 255 : uv_ac ];
	}

	int32_t min_log2 = 0;
	int32_t max_log2 = 1;

	while ( ( 64 << min_log2 ) < into.sb_cols )
		min_log2++;

	while ( ( into.sb_cols >> max_log2 ) >= 4 )
		max_log2++;

	max_log2--;
	into.tile_cols_log2 = min_log2;

	for ( int32_t ones = max_log2 - min_log2; ones > 0 && vp9_read_bits ( from, 1 ); ones-- )
		into.tile_cols_log2++;

	into.tile_rows_log2 = static_cast < int32_t > ( vp9_read_bits ( from, 1 ) );

	if ( into.tile_rows_log2 )
		into.tile_rows_log2 += static_cast < int32_t > ( vp9_read_bits ( from, 1 ) );

	into.header_size = static_cast < int32_t > ( vp9_read_bits ( from, 16 ) );

	return into.header_size > 0;
}

int32_t media::vp9_free_slot ( const vp9_decoder& with ) {
	for ( int32_t slot = 0; slot < vp9_pool_size; slot++ ) {
		bool used = slot == with.prev_frame;

		for ( int32_t i = 0; i < 8 && !used; i++ )
			used = with.ref_map [ i ] == slot;

		if ( !used )
			return slot;
	}

	return -1;
}

void media::vp9_decode_block ( vp9_decoder& into, vp9_lane& lane, int32_t mi_row, int32_t mi_col, int32_t size ) {
	int32_t wide = vp9_wide_8x8 [ size ];
	int32_t high = vp9_high_8x8 [ size ];
	int32_t x_mis = wide < into.mi_cols - mi_col ? wide : into.mi_cols - mi_col;
	int32_t y_mis = high < into.mi_rows - mi_row ? high : into.mi_rows - mi_row;
	int32_t index = mi_row * into.mi_cols + mi_col;
	vp9_block& info = into.blocks [ index ];
	vp9_frame& frame = into.pool [ into.current ];

	info = vp9_block { };
	info.size = static_cast < uint8_t > ( size );

	for ( int32_t y = 0; y < y_mis; y++ )
		for ( int32_t x = 0; x < x_mis; x++ )
			into.grid [ ( mi_row + y ) * into.mi_cols + mi_col + x ] = index;

	if ( !vp9_read_modes ( into, lane, info, mi_row, mi_col, x_mis, y_mis ) )
		lane.corrupt = true;

	bool inter = info.ref [ 0 ] > 0;
	int32_t to_right = ( into.mi_cols - wide - mi_col ) * 64;
	int32_t to_bottom = ( into.mi_rows - high - mi_row ) * 64;

	if ( info.skip ) {
		for ( int32_t plane = 0; plane < 3; plane++ ) {
			int32_t ss_x = plane ? into.ss_x : 0;
			int32_t ss_y = plane ? into.ss_y : 0;
			int32_t across = ( wide * 2 ) >> ss_x;
			int32_t down = ( high * 2 ) >> ss_y;
			uint8_t* above = into.above_nonzero [ plane ].data ( ) + ( ( mi_col * 2 ) >> ss_x );
			uint8_t* left = lane.left_nonzero [ plane ] + ( ( ( mi_row * 2 ) & 15 ) >> ss_y );

			for ( int32_t i = 0; i < ( across < 1 ? 1 : across ); i++ )
				above [ i ] = 0;

			for ( int32_t i = 0; i < ( down < 1 ? 1 : down ); i++ )
				left [ i ] = 0;
		}
	}

	if ( inter )
		vp9_predict_inter ( into, lane, info, mi_row, mi_col );

	int32_t total = 0;

	for ( int32_t plane = 0; plane < 3; plane++ ) {
		if ( inter && info.skip )
			break;

		int32_t ss_x = plane ? into.ss_x : 0;
		int32_t ss_y = plane ? into.ss_y : 0;
		int32_t tx = plane ? vp9_uv_tx ( info, ss_x, ss_y ) : info.tx;
		int32_t step = 1 << tx;
		int32_t across = ( wide * 2 ) >> ss_x;
		int32_t down = ( high * 2 ) >> ss_y;

		across = across < 1 ? 1 : across;
		down = down < 1 ? 1 : down;

		int32_t max_wide = across + ( to_right >= 0 ? 0 : to_right >> ( 5 + ss_x ) );
		int32_t max_high = down + ( to_bottom >= 0 ? 0 : to_bottom >> ( 5 + ss_y ) );
		int32_t origin_x = ( mi_col * 8 ) >> ss_x;
		int32_t origin_y = ( mi_row * 8 ) >> ss_y;
		int32_t plane_width = ( into.mi_cols * 8 ) >> ss_x;
		int32_t plane_height = ( into.mi_rows * 8 ) >> ss_y;
		int32_t above_at = ( mi_col * 2 ) >> ss_x;
		int32_t left_at = ( ( mi_row * 2 ) & 15 ) >> ss_y;
		int32_t stride = frame.stride [ plane ];

		for ( int32_t row = 0; row < max_high; row += step ) {
			for ( int32_t col = 0; col < max_wide; col += step ) {
				int32_t x = origin_x + col * 4;
				int32_t y = origin_y + row * 4;
				int32_t type = 0;

				if ( !inter ) {
					int32_t mode = plane ? info.uv_mode : info.size < 3 ? info.sub_modes [ ( row << 1 ) + col ] : info.mode;
					bool top = row > 0 || mi_row > 0;
					bool left = col > 0 || mi_col > lane.tile.col_start;
					bool right = col + step < across;

					vp9_intra_predict ( frame, plane, x, y, tx, mode, top, left, right, plane_width, plane_height );

					if ( info.skip )
						continue;

					type = plane || into.lossless ? 0 : vp9_intra_tx_type [ mode ];
				}

				int32_t eob = vp9_read_tokens ( into, lane, plane, above_at + col, left_at + row, tx, tx == 3 ? 0 : type, inter, info.segment, max_wide - col, max_high - row );

				total += eob;

				if ( eob > 0 ) {
					uint16_t* out = frame.planes [ plane ].data ( ) + y * stride + x;

					if ( into.lossless )
						vp9_walsh_add ( lane.coefficients, out, stride, into.depth );
					else
						vp9_inverse_add ( lane.coefficients, tx, tx == 3 ? 0 : type, out, stride, into.depth );

					int32_t count = 16 << ( tx << 1 );

					for ( int32_t i = 0; i < count; i++ )
						lane.coefficients [ i ] = 0;
				}
			}
		}
	}

	if ( inter && !info.skip && size >= 3 && total == 0 )
		info.skip = 1;
}

void media::vp9_decode_partition ( vp9_decoder& into, vp9_lane& lane, int32_t mi_row, int32_t mi_col, int32_t size, int32_t log4 ) {
	if ( mi_row >= into.mi_rows || mi_col >= into.mi_cols )
		return;

	int32_t log8 = log4 - 1;
	int32_t count8 = 1 << log8;
	int32_t half = count8 >> 1;
	bool has_rows = mi_row + half < into.mi_rows;
	bool has_cols = mi_col + half < into.mi_cols;
	int32_t above = ( into.above_partition [ mi_col ] >> log8 ) & 1;
	int32_t left = ( lane.left_partition [ mi_row & 7 ] >> log8 ) & 1;
	int32_t context = left * 2 + above + log8 * 4;
	const uint8_t* probs = into.key || into.intra_only ? vp9_kf_partition_probs [ context ] : into.probs.partition [ context ];
	int32_t partition = 3;

	if ( has_rows && has_cols )
		partition = vp8_tree ( lane.bools, vp9_partition_tree, probs );
	else if ( !has_rows && has_cols )
		partition = vp8_bool ( lane.bools, probs [ 1 ] ) ? 3 : 1;
	else if ( has_rows && !has_cols )
		partition = vp8_bool ( lane.bools, probs [ 2 ] ) ? 3 : 2;

	lane.counts.partition [ context ] [ partition ]++;

	int32_t sub = partition == 0 ? size : size - partition;

	if ( !half ) {
		vp9_decode_block ( into, lane, mi_row, mi_col, sub );
	} else if ( partition == 0 ) {
		vp9_decode_block ( into, lane, mi_row, mi_col, sub );
	} else if ( partition == 1 ) {
		vp9_decode_block ( into, lane, mi_row, mi_col, sub );

		if ( has_rows )
			vp9_decode_block ( into, lane, mi_row + half, mi_col, sub );
	} else if ( partition == 2 ) {
		vp9_decode_block ( into, lane, mi_row, mi_col, sub );

		if ( has_cols )
			vp9_decode_block ( into, lane, mi_row, mi_col + half, sub );
	} else {
		vp9_decode_partition ( into, lane, mi_row, mi_col, sub, log8 );
		vp9_decode_partition ( into, lane, mi_row, mi_col + half, sub, log8 );
		vp9_decode_partition ( into, lane, mi_row + half, mi_col, sub, log8 );
		vp9_decode_partition ( into, lane, mi_row + half, mi_col + half, sub, log8 );
	}

	if ( size == 3 || partition != 3 ) {
		for ( int32_t i = 0; i < count8; i++ ) {
			into.above_partition [ mi_col + i ] = vp9_above_partition [ sub ];
			lane.left_partition [ ( mi_row + i ) & 7 ] = vp9_left_partition [ sub ];
		}
	}
}

bool media::vp9_decode_tiles ( vp9_decoder& into, const uint8_t* data, int64_t size ) {
	int32_t tile_cols = 1 << into.tile_cols_log2;
	int32_t tile_rows = 1 << into.tile_rows_log2;
	int32_t aligned = into.sb_cols * 8;
	const uint8_t* end = data + size;

	for ( int32_t plane = 0; plane < 3; plane++ ) {
		into.above_nonzero [ plane ].clear ( );
		into.above_nonzero [ plane ].resize ( aligned * 2 + 16 );
	}

	into.above_partition.clear ( );
	into.above_partition.resize ( aligned + 8 );
	into.lanes.resize ( tile_cols );

	for ( vp9_lane& each : into.lanes ) {
		each.counts = vp9_counts ( );
		each.corrupt = false;
	}

	vp9_tile_job job;

	job.into = &into;

	for ( int32_t tile_row = 0; tile_row < tile_rows; tile_row++ ) {
		for ( int32_t tile_col = 0; tile_col < tile_cols; tile_col++ ) {
			vp9_lane& lane = into.lanes [ tile_col ];
			bool last = tile_row == tile_rows - 1 && tile_col == tile_cols - 1;
			int64_t length = end - data;

			if ( !last ) {
				if ( end - data < 4 )
					return false;

				length = ( static_cast < int64_t > ( data [ 0 ] ) << 24 ) | ( data [ 1 ] << 16 ) | ( data [ 2 ] << 8 ) | data [ 3 ];
				data += 4;

				if ( length > end - data )
					return false;
			}

			int32_t col_start = ( ( tile_col * into.sb_cols ) >> into.tile_cols_log2 ) << 3;
			int32_t col_end = ( ( ( tile_col + 1 ) * into.sb_cols ) >> into.tile_cols_log2 ) << 3;
			int32_t row_start = ( ( tile_row * into.sb_rows ) >> into.tile_rows_log2 ) << 3;
			int32_t row_end = ( ( ( tile_row + 1 ) * into.sb_rows ) >> into.tile_rows_log2 ) << 3;

			lane.tile.col_start = col_start < into.mi_cols ? col_start : into.mi_cols;
			lane.tile.col_end = col_end < into.mi_cols ? col_end : into.mi_cols;
			lane.tile.row_start = row_start < into.mi_rows ? row_start : into.mi_rows;
			lane.tile.row_end = row_end < into.mi_rows ? row_end : into.mi_rows;
			lane.data = data;
			lane.size = length;
			data += length;
		}

		host::share_each ( vp9_tile_columns, &job, tile_cols );
	}

	uint32_t* total = reinterpret_cast < uint32_t* > ( &into.counts );
	int32_t count = static_cast < int32_t > ( sizeof ( vp9_counts ) / sizeof ( uint32_t ) );

	for ( const vp9_lane& each : into.lanes ) {
		const uint32_t* part = reinterpret_cast < const uint32_t* > ( &each.counts );

		for ( int32_t i = 0; i < count; i++ )
			total [ i ] += part [ i ];

		into.corrupt = into.corrupt || each.corrupt;
	}

	return !into.corrupt;
}

void media::vp9_tile_columns ( void* context, int32_t first, int32_t last ) {
	vp9_tile_job& job = *static_cast < vp9_tile_job* > ( context );

	for ( int32_t col = first; col < last; col++ )
		vp9_decode_tile ( *job.into, job.into->lanes [ col ] );
}

void media::vp9_decode_tile ( vp9_decoder& into, vp9_lane& lane ) {
	vp8_bools_start ( lane.bools, lane.data, lane.size );

	if ( vp8_bool ( lane.bools, 128 ) ) {
		lane.corrupt = true;

		return;
	}

	for ( int32_t mi_row = lane.tile.row_start; mi_row < lane.tile.row_end; mi_row += 8 ) {
		for ( int32_t plane = 0; plane < 3; plane++ )
			for ( int32_t i = 0; i < 16; i++ )
				lane.left_nonzero [ plane ] [ i ] = 0;

		for ( int32_t i = 0; i < 8; i++ )
			lane.left_partition [ i ] = 0;

		for ( int32_t mi_col = lane.tile.col_start; mi_col < lane.tile.col_end; mi_col += 8 )
			vp9_decode_partition ( into, lane, mi_row, mi_col, 12, 4 );
	}
}

bool media::vp9_frame_decode ( vp9_decoder& into, const uint8_t* data, int64_t size ) {
	vp9_bits from;

	from.data = data;
	from.size = size;
	into.corrupt = false;

	if ( !vp9_uncompressed_header ( into, from ) )
		return false;

	if ( into.show_existing )
		return true;

	int64_t start = ( from.position + 7 ) >> 3;

	if ( start + into.header_size > size )
		return false;

	into.use_prev_motion = !into.error_resilient && into.width == into.last_width && into.height == into.last_height && !into.last_intra_only && into.last_show && !into.last_key && into.prev_frame >= 0;
	into.probs = into.contexts [ into.context_index ];
	into.counts = vp9_counts ( );

	if ( !vp9_compressed_header ( into, data + start, into.header_size ) )
		return false;

	into.current = vp9_free_slot ( into );

	if ( into.current < 0 )
		return false;

	vp9_frame& frame = into.pool [ into.current ];

	vp9_frame_make ( frame, into );
	frame.intra_only = into.key || into.intra_only;
	into.blocks.resize ( into.mi_cols * into.mi_rows );
	into.grid.clear ( );
	into.grid.resize ( into.mi_cols * into.mi_rows );

	bool fine = vp9_decode_tiles ( into, data + start + into.header_size, size - start - into.header_size );

	vp9_loop_filter ( into );

	if ( !into.error_resilient && !into.parallel ) {
		vp9_adapt_coefficients ( into );

		if ( !into.key && !into.intra_only ) {
			vp9_adapt_modes ( into );
			vp9_adapt_motion ( into );
		}
	}

	if ( into.refresh_context )
		into.contexts [ into.context_index ] = into.probs;

	for ( int32_t i = 0; i < 8; i++ )
		if ( into.refresh & ( 1 << i ) )
			into.ref_map [ i ] = into.current;

	into.last_show = into.show;
	into.prev_frame = into.current;
	into.last_width = into.width;
	into.last_height = into.height;

	if ( into.segments.enabled ) {
		base::list < uint8_t > swap = static_cast < base::list < uint8_t >&& > ( into.segment_map );

		into.segment_map = static_cast < base::list < uint8_t >&& > ( into.last_segment_map );
		into.last_segment_map = static_cast < base::list < uint8_t >&& > ( swap );
	}

	if ( into.show )
		into.shown = into.current;

	return fine;
}

int32_t media::vp9_superframe ( const uint8_t* data, int64_t size, int64_t* sizes ) {
	if ( size < 1 )
		return 0;

	uint8_t marker = data [ size - 1 ];

	if ( ( marker & 0xE0 ) != 0xC0 )
		return 0;

	int32_t frames = ( marker & 7 ) + 1;
	int32_t magnitude = ( ( marker >> 3 ) & 3 ) + 1;
	int64_t index_size = 2 + static_cast < int64_t > ( magnitude ) * frames;

	if ( size < index_size || data [ size - index_size ] != marker )
		return 0;

	const uint8_t* at = data + size - index_size + 1;

	for ( int32_t i = 0; i < frames; i++ ) {
		int64_t value = 0;

		for ( int32_t j = 0; j < magnitude; j++ )
			value |= static_cast < int64_t > ( *at++ ) << ( j * 8 );

		sizes [ i ] = value;
	}

	return frames;
}

bool media::vp9_packet ( vp9_decoder& into, const uint8_t* data, int64_t size ) {
	int64_t sizes [ 8 ] = { };
	int32_t frames = vp9_superframe ( data, size, sizes );
	bool fine = true;

	into.shown = -1;

	if ( frames == 0 )
		return vp9_frame_decode ( into, data, size );

	const uint8_t* at = data;
	const uint8_t* end = data + size;

	for ( int32_t i = 0; i < frames; i++ ) {
		if ( sizes [ i ] <= 0 || sizes [ i ] > end - at )
			return false;

		fine = vp9_frame_decode ( into, at, sizes [ i ] ) && fine;
		at += sizes [ i ];
	}

	return fine;
}

bool media::vp9_packet_info ( const uint8_t* data, int64_t size, bool& key, bool& shown ) {
	int64_t sizes [ 8 ] = { };
	int32_t frames = vp9_superframe ( data, size, sizes );

	key = false;
	shown = false;

	if ( frames == 0 ) {
		frames = 1;
		sizes [ 0 ] = size;
	}

	const uint8_t* at = data;

	for ( int32_t i = 0; i < frames; i++ ) {
		vp9_bits from;

		from.data = at;
		from.size = sizes [ i ];

		if ( vp9_read_bits ( from, 2 ) != 2 )
			return false;

		int32_t profile = static_cast < int32_t > ( vp9_read_bits ( from, 1 ) );

		profile |= static_cast < int32_t > ( vp9_read_bits ( from, 1 ) ) << 1;

		if ( profile > 2 )
			vp9_read_bits ( from, 1 );

		if ( vp9_read_bits ( from, 1 ) ) {
			shown = true;
		} else {
			bool frame_key = vp9_read_bits ( from, 1 ) == 0;
			bool frame_shown = vp9_read_bits ( from, 1 ) != 0;

			if ( i == 0 )
				key = frame_key;

			shown = shown || frame_shown;
		}

		at += sizes [ i ];
	}

	return true;
}

void media::vp9_to_rgba ( const vp9_decoder& from, uint8_t* rgba ) {
	if ( from.shown < 0 )
		return;

	vp9_rgba_job job;

	job.from = &from;
	job.rgba = rgba;
	host::share_rows ( vp9_rgba_rows, &job, from.pool [ from.shown ].height );
}

void media::vp9_rgba_rows ( void* context, int32_t first, int32_t last ) {
	const vp9_rgba_job& job = *static_cast < const vp9_rgba_job* > ( context );
	const vp9_decoder& from = *job.from;
	uint8_t* rgba = job.rgba;
	const vp9_frame& frame = from.pool [ from.shown ];
	int32_t shift = frame.depth - 8;
	bool wide_gamut = from.color_space == 2;
	bool full = from.color_range == 1;
	int32_t red_v = wide_gamut ? ( full ? 103206 : 117489 ) : ( full ? 91881 : 104597 );
	int32_t green_u = wide_gamut ? ( full ? 12276 : 13975 ) : ( full ? 22554 : 25675 );
	int32_t green_v = wide_gamut ? ( full ? 30679 : 34925 ) : ( full ? 46802 : 53279 );
	int32_t blue_u = wide_gamut ? ( full ? 121609 : 138438 ) : ( full ? 116130 : 132201 );
	int32_t luma_scale = full ? 65536 : 76309;
	int32_t luma_offset = full ? 0 : 16;
	int32_t half_w = ( frame.width + frame.ss_x ) >> frame.ss_x;
	int32_t half_h = ( frame.height + frame.ss_y ) >> frame.ss_y;

	for ( int32_t y = first; y < last; y++ ) {
		for ( int32_t x = 0; x < frame.width; x++ ) {
			int32_t cx = x >> frame.ss_x;
			int32_t cy = y >> frame.ss_y;
			int32_t nx = frame.ss_x ? ( ( x & 1 ) ? cx + 1 : cx - 1 ) : cx;
			int32_t ny = frame.ss_y ? ( ( y & 1 ) ? cy + 1 : cy - 1 ) : cy;

			nx = nx < 0 ? 0 : nx > half_w - 1 ? half_w - 1 : nx;
			ny = ny < 0 ? 0 : ny > half_h - 1 ? half_h - 1 : ny;

			int32_t chroma [ 2 ] = { };

			for ( int32_t k = 0; k < 2; k++ ) {
				const uint16_t* c = frame.planes [ 1 + k ].data ( );
				int32_t pitch = frame.stride [ 1 + k ];
				int32_t near = c [ cy * pitch + cx ];
				int32_t across = c [ cy * pitch + nx ];
				int32_t down = c [ ny * pitch + cx ];
				int32_t diagonal = c [ ny * pitch + nx ];

				chroma [ k ] = ( 9 * near + 3 * across + 3 * down + diagonal + 8 ) >> 4;
				chroma [ k ] = ( chroma [ k ] >> shift ) - 128;
			}

			int32_t l = ( ( frame.planes [ 0 ] [ y * frame.stride [ 0 ] + x ] >> shift ) - luma_offset ) * luma_scale;
			int32_t r = ( l + red_v * chroma [ 1 ] + 32768 ) >> 16;
			int32_t g = ( l - green_u * chroma [ 0 ] - green_v * chroma [ 1 ] + 32768 ) >> 16;
			int32_t b = ( l + blue_u * chroma [ 0 ] + 32768 ) >> 16;
			uint8_t* pixel = rgba + ( static_cast < int64_t > ( y ) * frame.width + x ) * 4;

			pixel [ 0 ] = static_cast < uint8_t > ( r < 0 ? 0 : r > 255 ? 255 : r );
			pixel [ 1 ] = static_cast < uint8_t > ( g < 0 ? 0 : g > 255 ? 255 : g );
			pixel [ 2 ] = static_cast < uint8_t > ( b < 0 ? 0 : b > 255 ? 255 : b );
			pixel [ 3 ] = 255;
		}
	}
}