#include "media/video/hevc/hevc_syntax/hevc_syntax.h"
#include "media/video/hevc/hevc_cabac/hevc_cabac.h"
#include "media/video/hevc/hevc_residual/hevc_residual.h"
#include "media/video/hevc/hevc_transform/hevc_transform.h"
#include "media/video/hevc/hevc_intra/hevc_intra.h"
#include "media/video/hevc/hevc_motion/hevc_motion.h"
#include "media/video/hevc/hevc_tables/hevc_tables.h"
#include "media/video/avc/avc_cabac/avc_cabac.h"
#include "base/math/math.h"

void media::hevc_sao_syntax ( hevc_decoder& decoder, int32_t rx, int32_t ry ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_pps& pps = *decoder.pps;
	const hevc_slice& slice = decoder.slice;
	int32_t rs = decoder.ctb_addr_rs;
	int32_t ts = decoder.ctb_addr_ts;
	hevc_sao& sao = decoder.sao [ rs ];
	bool merge_left = false;
	bool merge_up = false;

	sao = hevc_sao ( );

	if ( rx > 0 ) {
		bool in_slice = rs > slice.address_rs;
		bool in_tile = decoder.tile_id [ ts ] == decoder.tile_id [ decoder.rs_to_ts [ rs - 1 ] ];

		if ( in_slice && in_tile )
			merge_left = hevc_bin ( decoder, hevc_sao_merge ) != 0;
	}

	if ( ry > 0 && !merge_left ) {
		bool in_slice = rs - sps.ctb_cols >= slice.address_rs;
		bool in_tile = decoder.tile_id [ ts ] == decoder.tile_id [ decoder.rs_to_ts [ rs - sps.ctb_cols ] ];

		if ( in_slice && in_tile )
			merge_up = hevc_bin ( decoder, hevc_sao_merge ) != 0;
	}

	if ( merge_left ) {
		sao = decoder.sao [ rs - 1 ];

		return;
	}

	if ( merge_up ) {
		sao = decoder.sao [ rs - sps.ctb_cols ];

		return;
	}

	int32_t components = sps.chroma_array != 0 ? 3 : 1;

	for ( int32_t c = 0; c < components; c++ ) {
		if ( !( ( slice.sao_luma && c == 0 ) || ( slice.sao_chroma && c > 0 ) ) )
			continue;

		if ( c == 2 ) {
			sao.type [ 2 ] = sao.type [ 1 ];
			sao.eo_class [ 2 ] = sao.eo_class [ 1 ];
		} else if ( hevc_bin ( decoder, hevc_sao_type ) ) {
			sao.type [ c ] = hevc_bypass_bin ( decoder ) ? 2 : 1;
		}

		if ( sao.type [ c ] == 0 )
			continue;

		int32_t depth = c == 0 ? sps.depth : sps.chroma_depth;
		int32_t top = ( 1 << ( base::least ( depth, 10 ) - 5 ) ) - 1;
		int32_t scale = c == 0 ? pps.sao_shift_luma : pps.sao_shift_chroma;
		int32_t magnitudes [ 4 ] = { };

		for ( int32_t i = 0; i < 4; i++ ) {
			int32_t value = 0;

			while ( value < top && hevc_bypass_bin ( decoder ) )
				value++;

			magnitudes [ i ] = value;
		}

		if ( sao.type [ c ] == 1 ) {
			for ( int32_t i = 0; i < 4; i++ ) {
				int32_t value = magnitudes [ i ];

				if ( value != 0 && hevc_bypass_bin ( decoder ) )
					value = -value;

				sao.offsets [ c ] [ i ] = value * ( 1 << scale );
			}

			sao.band [ c ] = static_cast < int32_t > ( hevc_bypass_bits ( decoder, 5 ) );
		} else {
			for ( int32_t i = 0; i < 4; i++ )
				sao.offsets [ c ] [ i ] = ( i < 2 ? magnitudes [ i ] : -magnitudes [ i ] ) * ( 1 << scale );

			if ( c == 0 )
				sao.eo_class [ 0 ] = static_cast < int32_t > ( hevc_bypass_bits ( decoder, 2 ) );

			if ( c == 1 )
				sao.eo_class [ 1 ] = static_cast < int32_t > ( hevc_bypass_bits ( decoder, 2 ) );
		}
	}
}

void media::hevc_start_group ( hevc_decoder& decoder, int32_t x, int32_t y ) {
	const hevc_sps& sps = *decoder.sps;
	int32_t previous = decoder.last_qp;
	int32_t mask = ( 1 << sps.log2_ctb ) - 1;
	int32_t left = previous;
	int32_t above = previous;

	if ( ( x & mask ) != 0 )
		left = hevc_cell_at ( decoder, x - 1, y ).qp;

	if ( ( y & mask ) != 0 )
		above = hevc_cell_at ( decoder, x, y - 1 ).qp;

	decoder.qg_x = x;
	decoder.qg_y = y;
	decoder.qp_pred = ( left + above + 1 ) >> 1;
	decoder.qp_delta_coded = false;
	decoder.qp_delta = 0;
}

int32_t media::hevc_unit_qp ( const hevc_decoder& decoder ) {
	int32_t offset = 6 * ( decoder.sps->depth - 8 );

	return ( ( decoder.qp_pred + decoder.qp_delta + 52 + 2 * offset ) % ( 52 + offset ) ) - offset;
}

int32_t media::hevc_component_qp ( const hevc_decoder& decoder, const hevc_unit& unit, int32_t c ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_pps& pps = *decoder.pps;

	if ( c == 0 )
		return unit.qp + 6 * ( sps.depth - 8 );

	int32_t offset = 6 * ( sps.chroma_depth - 8 );
	int32_t extra = c == 1 ? pps.cb_offset + decoder.slice.cb_offset + decoder.cu_cb_offset : pps.cr_offset + decoder.slice.cr_offset + decoder.cu_cr_offset;
	int32_t qpi = base::clamp ( unit.qp + extra, -offset, 57 );
	int32_t qpc = 0;

	if ( sps.chroma_array == 1 )
		qpc = qpi < 30 ? qpi : qpi > 43 ? qpi - 6 : hevc_chroma_qp [ qpi - 30 ];
	else
		qpc = base::least ( qpi, 51 );

	return qpc + offset;
}

void media::hevc_mark_edge ( hevc_decoder& decoder, bool vertical, int32_t x, int32_t y, int32_t length, uint8_t value ) {
	const hevc_sps& sps = *decoder.sps;
	base::list < uint8_t >& edges = decoder.edges [ vertical ? 0 : 1 ];

	if ( vertical ? ( x & 7 ) != 0 : ( y & 7 ) != 0 )
		return;

	for ( int32_t k = 0; k < length; k += 4 ) {
		int32_t px = vertical ? x : x + k;
		int32_t py = vertical ? y + k : y;

		if ( px >= sps.width || py >= sps.height )
			break;

		uint8_t& slot = edges [ ( py >> 2 ) * decoder.cell_cols + ( px >> 2 ) ];

		if ( value > slot )
			slot = value;
	}
}

bool media::hevc_edge_open ( const hevc_decoder& decoder, bool vertical, int32_t x, int32_t y ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_pps& pps = *decoder.pps;

	if ( vertical ? x == 0 : y == 0 )
		return false;

	int32_t nx = vertical ? x - 1 : x;
	int32_t ny = vertical ? y : y - 1;
	int32_t here = ( y >> sps.log2_ctb ) * sps.ctb_cols + ( x >> sps.log2_ctb );
	int32_t near = ( ny >> sps.log2_ctb ) * sps.ctb_cols + ( nx >> sps.log2_ctb );

	if ( here == near )
		return true;

	if ( !pps.filter_across_tiles && decoder.tile_id [ decoder.rs_to_ts [ here ] ] != decoder.tile_id [ decoder.rs_to_ts [ near ] ] )
		return false;

	if ( !decoder.slice.filter_across_slices && decoder.ctb_slice_rs [ here ] != decoder.ctb_slice_rs [ near ] )
		return false;

	return true;
}

void media::hevc_fill_cells ( hevc_decoder& decoder, int32_t x, int32_t y, int32_t width, int32_t height, uint8_t set, uint8_t clear ) {
	const hevc_sps& sps = *decoder.sps;

	for ( int32_t j = y; j < y + height && j < sps.height; j += 4 ) {
		for ( int32_t i = x; i < x + width && i < sps.width; i += 4 ) {
			hevc_cell& cell = hevc_cell_at ( decoder, i, j );

			cell.flags = static_cast < uint8_t > ( ( cell.flags & ~clear ) | set );
		}
	}
}

int32_t media::hevc_luma_mode ( hevc_decoder& decoder, int32_t x, int32_t y, bool predicted, int32_t index, int32_t remainder ) {
	const hevc_sps& sps = *decoder.sps;
	int32_t candidates [ 2 ] = { 1, 1 };

	for ( int32_t k = 0; k < 2; k++ ) {
		int32_t nx = k == 0 ? x - 1 : x;
		int32_t ny = k == 0 ? y : y - 1;

		if ( !hevc_available ( decoder, x, y, nx, ny ) )
			continue;

		const hevc_cell& cell = hevc_cell_at ( decoder, nx, ny );

		if ( !( cell.flags & hevc_cell_intra ) || ( cell.flags & hevc_cell_pcm ) )
			continue;

		if ( k == 1 && ny < ( ( y >> sps.log2_ctb ) << sps.log2_ctb ) )
			continue;

		candidates [ k ] = cell.intra_mode;
	}

	int32_t list [ 3 ] = { };
	int32_t a = candidates [ 0 ];
	int32_t b = candidates [ 1 ];

	if ( a == b ) {
		if ( a < 2 ) {
			list [ 0 ] = 0;
			list [ 1 ] = 1;
			list [ 2 ] = 26;
		} else {
			list [ 0 ] = a;
			list [ 1 ] = 2 + ( ( a + 29 ) % 32 );
			list [ 2 ] = 2 + ( ( a - 2 + 1 ) % 32 );
		}
	} else {
		list [ 0 ] = a;
		list [ 1 ] = b;
		list [ 2 ] = a != 0 && b != 0 ? 0 : a != 1 && b != 1 ? 1 : 26;
	}

	if ( predicted )
		return list [ index ];

	for ( int32_t i = 0; i < 2; i++ ) {
		for ( int32_t j = i + 1; j < 3; j++ ) {
			if ( list [ i ] > list [ j ] ) {
				int32_t swap = list [ i ];

				list [ i ] = list [ j ];
				list [ j ] = swap;
			}
		}
	}

	int32_t mode = remainder;

	for ( int32_t i = 0; i < 3; i++ )
		if ( mode >= list [ i ] )
			mode++;

	return mode;
}

int32_t media::hevc_chroma_from ( const hevc_decoder& decoder, int32_t syntax, int32_t luma ) {
	constexpr int32_t choices [ 4 ] = { 0, 26, 10, 1 };
	int32_t mode = luma;

	if ( syntax < 4 )
		mode = choices [ syntax ] == luma ? 34 : choices [ syntax ];

	if ( decoder.sps->chroma_array == 2 )
		mode = hevc_mode_422 [ mode ];

	return mode;
}

bool media::hevc_pcm_samples ( hevc_decoder& decoder, const hevc_unit& unit ) {
	const hevc_sps& sps = *decoder.sps;
	hevc_picture& picture = decoder.pool [ decoder.current ];
	base::bits_in samples;
	int32_t size = 1 << unit.log2;

	samples.data = decoder.cabac.data;
	samples.size = decoder.cabac.size;
	samples.at = ( decoder.cabac.at + 7 ) & ~static_cast < int64_t > ( 7 );

	for ( int32_t j = 0; j < size; j++ )
		for ( int32_t i = 0; i < size; i++ )
			picture.planes [ 0 ] [ ( unit.y + j ) * picture.stride [ 0 ] + unit.x + i ] = static_cast < uint16_t > ( base::bits_take ( samples, sps.pcm_depth ) << ( sps.depth - sps.pcm_depth ) );

	if ( sps.chroma_array != 0 ) {
		int32_t width = size >> sps.sub_x;
		int32_t height = size >> sps.sub_y;
		int32_t cx = unit.x >> sps.sub_x;
		int32_t cy = unit.y >> sps.sub_y;

		for ( int32_t c = 1; c < 3; c++ )
			for ( int32_t j = 0; j < height; j++ )
				for ( int32_t i = 0; i < width; i++ )
					picture.planes [ c ] [ ( cy + j ) * picture.stride [ c ] + cx + i ] = static_cast < uint16_t > ( base::bits_take ( samples, sps.pcm_chroma_depth ) << ( sps.chroma_depth - sps.pcm_chroma_depth ) );
	}

	if ( samples.failed )
		return false;

	avc_cabac_start ( decoder.cabac, decoder.cabac.data, decoder.cabac.size, samples.at );

	return true;
}

void media::hevc_add_residual ( hevc_decoder& decoder, int32_t c, int32_t x, int32_t y, int32_t size, const int32_t* residual ) {
	hevc_picture& picture = decoder.pool [ decoder.current ];
	int32_t high = ( 1 << ( c ? picture.chroma_depth : picture.depth ) ) - 1;
	int32_t stride = picture.stride [ c ];
	uint16_t* out = picture.planes [ c ].data ( ) + y * stride + x;

	for ( int32_t j = 0; j < size; j++ )
		for ( int32_t i = 0; i < size; i++ )
			out [ j * stride + i ] = static_cast < uint16_t > ( base::clamp ( out [ j * stride + i ] + residual [ j * size + i ], 0, high ) );
}

void media::hevc_block_residual ( hevc_decoder& decoder, const hevc_unit& unit, int32_t c, int32_t x, int32_t y, int32_t log2, int32_t mode, bool coded, bool cross ) {
	const hevc_sps& sps = *decoder.sps;
	int32_t size = 1 << log2;
	int32_t* residual = decoder.residual [ c ];
	bool applied = coded;

	if ( coded ) {
		hevc_block block;

		block.component = c;
		block.log2 = log2;
		block.mode = unit.intra ? mode : -1;

		if ( !hevc_residual_coding ( decoder, unit, block ) )
			return;

		if ( !unit.bypass )
			hevc_dequantize ( decoder, unit, block, hevc_component_qp ( decoder, unit, c ), decoder.coefficients );

		hevc_inverse ( decoder, unit, block, decoder.coefficients, residual );

		bool implicit = unit.intra && sps.implicit_rdpcm && ( mode == 10 || mode == 26 );

		if ( ( unit.bypass || block.transform_skip ) && ( block.explicit_rdpcm || implicit ) )
			hevc_rdpcm ( residual, size, block.explicit_rdpcm ? block.rdpcm_dir != 0 : mode == 26 );
	} else {
		for ( int32_t i = 0; i < size * size; i++ )
			residual [ i ] = 0;
	}

	if ( cross && c > 0 && unit.res_scale != 0 ) {
		const int32_t* luma = decoder.residual [ 0 ];

		for ( int32_t i = 0; i < size * size; i++ )
			residual [ i ] += ( unit.res_scale * ( ( luma [ i ] << sps.chroma_depth ) >> sps.depth ) ) >> 3;

		applied = true;
	}

	if ( applied )
		hevc_add_residual ( decoder, c, x, y, size, residual );
}

int32_t media::hevc_cross_scale ( hevc_decoder& decoder, int32_t c ) {
	int32_t magnitude = 0;

	while ( magnitude < 4 && hevc_bin ( decoder, hevc_res_scale + 4 * c + magnitude ) )
		magnitude++;

	if ( magnitude == 0 )
		return 0;

	int32_t sign = static_cast < int32_t > ( hevc_bin ( decoder, hevc_res_sign + c ) );

	return ( 1 << ( magnitude - 1 ) ) * ( 1 - 2 * sign );
}

int32_t media::hevc_part_index ( const hevc_unit& unit, int32_t x, int32_t y ) {
	if ( unit.part != 3 )
		return 0;

	int32_t half = 1 << ( unit.log2 - 1 );

	return ( y - unit.y >= half ? 2 : 0 ) + ( x - unit.x >= half ? 1 : 0 );
}

bool media::hevc_transform_unit ( hevc_decoder& decoder, hevc_unit& unit, int32_t x0, int32_t y0, int32_t xb, int32_t yb, int32_t log2, int32_t depth, int32_t index, bool luma, const bool* cb, const bool* cr, const bool* parent_cb, const bool* parent_cr ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_pps& pps = *decoder.pps;
	int32_t array = sps.chroma_array;
	bool small = array != 3 && log2 == 2;
	int32_t log2c = base::most ( 2, log2 - ( array == 3 ? 0 : 1 ) );
	const bool* use_cb = small ? parent_cb : cb;
	const bool* use_cr = small ? parent_cr : cr;
	bool chroma = array != 0 && ( use_cb [ 0 ] || use_cr [ 0 ] || ( array == 2 && ( use_cb [ 1 ] || use_cr [ 1 ] ) ) );
	int32_t part = hevc_part_index ( unit, x0, y0 );
	int32_t size = 1 << log2;

	if ( luma || chroma ) {
		if ( pps.qp_delta_enabled && !decoder.qp_delta_coded ) {
			decoder.qp_delta = hevc_read_qp_delta ( decoder );
			decoder.qp_delta_coded = true;

			int32_t offset = 6 * ( sps.depth - 8 );

			if ( decoder.qp_delta < -( 26 + offset / 2 ) || decoder.qp_delta > 25 + offset / 2 ) {
				decoder.corrupt = true;

				return false;
			}

			unit.qp = hevc_unit_qp ( decoder );
		}

		if ( decoder.slice.chroma_qp_offsets && chroma && !unit.bypass && !decoder.chroma_offset_coded ) {
			bool flag = hevc_bin ( decoder, hevc_chroma_qp_flag ) != 0;
			int32_t pick = 0;

			if ( flag && pps.chroma_list_size > 1 )
				while ( pick < pps.chroma_list_size - 1 && hevc_bin ( decoder, hevc_chroma_qp_index ) )
					pick++;

			decoder.cu_cb_offset = flag ? pps.cb_list [ pick ] : 0;
			decoder.cu_cr_offset = flag ? pps.cr_list [ pick ] : 0;
			decoder.chroma_offset_coded = true;
		}
	}

	if ( x0 != unit.x && !decoder.slice.deblock_off )
		hevc_mark_edge ( decoder, true, x0, y0, size, 2 );

	if ( y0 != unit.y && !decoder.slice.deblock_off )
		hevc_mark_edge ( decoder, false, x0, y0, size, 2 );

	if ( luma )
		hevc_fill_cells ( decoder, x0, y0, size, size, hevc_cell_nonzero, 0 );

	int32_t luma_mode = unit.luma_modes [ part ];

	if ( unit.intra )
		hevc_predict_intra ( decoder, unit, 0, x0, y0, log2, luma_mode );

	hevc_block_residual ( decoder, unit, 0, x0, y0, log2, luma_mode, luma, false );

	if ( decoder.corrupt )
		return false;

	if ( array == 0 )
		return true;

	if ( !luma )
		for ( int32_t i = 0; i < size * size; i++ )
			decoder.residual [ 0 ] [ i ] = 0;

	int32_t blocks = array == 2 ? 2 : 1;

	if ( !small || index == 3 ) {
		int32_t bx = small ? xb : x0;
		int32_t by = small ? yb : y0;
		int32_t cx = bx >> sps.sub_x;
		int32_t cy = by >> sps.sub_y;
		int32_t chroma_part = small ? 0 : part;
		int32_t mode = unit.chroma_modes [ array == 3 ? chroma_part : 0 ];
		int32_t chroma_size = 1 << log2c;
		bool cross_allowed = pps.cross_component && luma && ( !unit.intra || unit.chroma_syntax [ array == 3 ? chroma_part : 0 ] == 4 );

		for ( int32_t c = 1; c < 3; c++ ) {
			const bool* flags = c == 1 ? use_cb : use_cr;

			unit.res_scale = 0;

			if ( cross_allowed )
				unit.res_scale = hevc_cross_scale ( decoder, c - 1 );

			for ( int32_t t = 0; t < blocks; t++ ) {
				int32_t ty = cy + t * chroma_size;

				if ( unit.intra )
					hevc_predict_intra ( decoder, unit, c, cx, ty, log2c, mode );

				hevc_block_residual ( decoder, unit, c, cx, ty, log2c, mode, flags [ t ], cross_allowed );

				if ( decoder.corrupt )
					return false;
			}
		}

		unit.res_scale = 0;
	}

	return true;
}

bool media::hevc_transform_tree ( hevc_decoder& decoder, hevc_unit& unit, int32_t x0, int32_t y0, int32_t xb, int32_t yb, int32_t log2, int32_t depth, int32_t index, int32_t top_depth, const bool* parent_cb, const bool* parent_cr ) {
	const hevc_sps& sps = *decoder.sps;
	int32_t array = sps.chroma_array;
	bool intra_split = unit.intra && unit.part == 3;
	bool split = false;

	if ( log2 <= sps.log2_max_tb && log2 > sps.log2_min_tb && depth < top_depth && !( intra_split && depth == 0 ) ) {
		split = hevc_bin ( decoder, hevc_split_transform + 5 - log2 ) != 0;
	} else {
		bool inter_split = sps.depth_inter == 0 && !unit.intra && unit.part != 0 && depth == 0;

		split = log2 > sps.log2_max_tb || ( intra_split && depth == 0 ) || inter_split;
	}

	bool cb [ 2 ] = { };
	bool cr [ 2 ] = { };

	if ( ( log2 > 2 && array != 0 ) || array == 3 ) {
		if ( depth == 0 || parent_cb [ 0 ] ) {
			cb [ 0 ] = hevc_bin ( decoder, hevc_cbf_chroma + depth ) != 0;

			if ( array == 2 && ( !split || log2 == 3 ) )
				cb [ 1 ] = hevc_bin ( decoder, hevc_cbf_chroma + depth ) != 0;
		}

		if ( depth == 0 || parent_cr [ 0 ] ) {
			cr [ 0 ] = hevc_bin ( decoder, hevc_cbf_chroma + depth ) != 0;

			if ( array == 2 && ( !split || log2 == 3 ) )
				cr [ 1 ] = hevc_bin ( decoder, hevc_cbf_chroma + depth ) != 0;
		}
	}

	if ( split ) {
		int32_t half = 1 << ( log2 - 1 );

		if ( array == 2 && log2 == 3 ) {
			bool both_cb [ 2 ] = { cb [ 0 ], cb [ 1 ] };
			bool both_cr [ 2 ] = { cr [ 0 ], cr [ 1 ] };

			for ( int32_t k = 0; k < 4; k++ )
				if ( !hevc_transform_tree ( decoder, unit, x0 + ( k & 1 ) * half, y0 + ( k >> 1 ) * half, x0, y0, log2 - 1, depth + 1, k, top_depth, both_cb, both_cr ) )
					return false;

			return true;
		}

		for ( int32_t k = 0; k < 4; k++ )
			if ( !hevc_transform_tree ( decoder, unit, x0 + ( k & 1 ) * half, y0 + ( k >> 1 ) * half, x0, y0, log2 - 1, depth + 1, k, top_depth, cb, cr ) )
				return false;

		return true;
	}

	bool luma = true;

	if ( unit.intra || depth != 0 || cb [ 0 ] || cr [ 0 ] || cb [ 1 ] || cr [ 1 ] )
		luma = hevc_bin ( decoder, hevc_cbf_luma + ( depth == 0 ? 1 : 0 ) ) != 0;

	return hevc_transform_unit ( decoder, unit, x0, y0, xb, yb, log2, depth, index, luma, cb, cr, parent_cb, parent_cr );
}

bool media::hevc_coding_unit ( hevc_decoder& decoder, int32_t x0, int32_t y0, int32_t log2, int32_t depth ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_pps& pps = *decoder.pps;
	const hevc_slice& slice = decoder.slice;
	hevc_unit unit;
	int32_t size = 1 << log2;

	unit.x = x0;
	unit.y = y0;
	unit.log2 = log2;
	unit.qp = hevc_unit_qp ( decoder );

	if ( pps.transquant_bypass )
		unit.bypass = hevc_bin ( decoder, hevc_bypass_flag ) != 0;

	if ( slice.type != hevc_slice_i ) {
		int32_t increment = 0;

		if ( hevc_available ( decoder, x0, y0, x0 - 1, y0 ) && ( hevc_cell_at ( decoder, x0 - 1, y0 ).flags & hevc_cell_skip ) )
			increment++;

		if ( hevc_available ( decoder, x0, y0, x0, y0 - 1 ) && ( hevc_cell_at ( decoder, x0, y0 - 1 ).flags & hevc_cell_skip ) )
			increment++;

		unit.skip = hevc_bin ( decoder, hevc_skip_flag + increment ) != 0;
	}

	for ( int32_t j = y0; j < y0 + size && j < sps.height; j += 4 ) {
		for ( int32_t i = x0; i < x0 + size && i < sps.width; i += 4 ) {
			hevc_cell& cell = hevc_cell_at ( decoder, i, j );

			cell.depth = static_cast < uint8_t > ( depth );
			cell.flags = static_cast < uint8_t > ( ( unit.skip ? hevc_cell_skip : 0 ) | ( unit.bypass ? hevc_cell_bypass | hevc_cell_unfiltered : 0 ) | hevc_cell_coded );
			cell.intra_mode = 1;
		}
	}

	bool open_left = !slice.deblock_off && hevc_edge_open ( decoder, true, x0, y0 );
	bool open_top = !slice.deblock_off && hevc_edge_open ( decoder, false, x0, y0 );

	if ( open_left )
		hevc_mark_edge ( decoder, true, x0, y0, size, 2 );

	if ( open_top )
		hevc_mark_edge ( decoder, false, x0, y0, size, 2 );

	bool merged = false;

	if ( unit.skip ) {
		if ( !hevc_prediction_unit ( decoder, unit, x0, y0, size, size, 0, merged ) )
			return false;
	} else {
		unit.intra = slice.type == hevc_slice_i ? true : hevc_bin ( decoder, hevc_pred_mode ) != 0;

		if ( !unit.intra || log2 == sps.log2_min_cb )
			unit.part = hevc_read_part_mode ( decoder, unit.intra, log2, sps.amp );

		if ( unit.intra && unit.part == 3 && log2 == 3 && sps.log2_min_tb > 2 ) {
			decoder.corrupt = true;

			return false;
		}

		if ( unit.intra ) {
			hevc_fill_cells ( decoder, x0, y0, size, size, hevc_cell_intra, 0 );

			if ( unit.part == 0 && sps.pcm && log2 >= sps.log2_min_pcm && log2 <= sps.log2_max_pcm )
				unit.pcm = avc_terminate ( decoder.cabac ) != 0;

			if ( unit.pcm ) {
				hevc_fill_cells ( decoder, x0, y0, size, size, static_cast < uint8_t > ( hevc_cell_pcm | ( sps.pcm_loop_off ? hevc_cell_unfiltered : 0 ) ), 0 );

				if ( !hevc_pcm_samples ( decoder, unit ) )
					return false;
			} else {
				int32_t count = unit.part == 3 ? 4 : 1;
				int32_t pb = unit.part == 3 ? size >> 1 : size;
				bool predicted [ 4 ] = { };
				int32_t indexes [ 4 ] = { };
				int32_t remainders [ 4 ] = { };

				for ( int32_t k = 0; k < count; k++ )
					predicted [ k ] = hevc_bin ( decoder, hevc_prev_intra ) != 0;

				for ( int32_t k = 0; k < count; k++ ) {
					if ( predicted [ k ] ) {
						int32_t index = 0;

						if ( hevc_bypass_bin ( decoder ) )
							index = hevc_bypass_bin ( decoder ) ? 2 : 1;

						indexes [ k ] = index;
					} else {
						remainders [ k ] = static_cast < int32_t > ( hevc_bypass_bits ( decoder, 5 ) );
					}
				}

				for ( int32_t k = 0; k < count; k++ ) {
					int32_t px = x0 + ( k & 1 ) * pb;
					int32_t py = y0 + ( k >> 1 ) * pb;
					int32_t mode = hevc_luma_mode ( decoder, px, py, predicted [ k ], indexes [ k ], remainders [ k ] );

					unit.luma_modes [ k ] = mode;

					for ( int32_t j = py; j < py + pb && j < sps.height; j += 4 )
						for ( int32_t i = px; i < px + pb && i < sps.width; i += 4 )
							hevc_cell_at ( decoder, i, j ).intra_mode = static_cast < uint8_t > ( mode );
				}

				if ( count == 1 )
					for ( int32_t k = 1; k < 4; k++ )
						unit.luma_modes [ k ] = unit.luma_modes [ 0 ];

				if ( sps.chroma_array == 3 ) {
					for ( int32_t k = 0; k < count; k++ ) {
						unit.chroma_syntax [ k ] = hevc_read_chroma_mode ( decoder );
						unit.chroma_modes [ k ] = hevc_chroma_from ( decoder, unit.chroma_syntax [ k ], unit.luma_modes [ k ] );
					}

					if ( count == 1 )
						for ( int32_t k = 1; k < 4; k++ ) {
							unit.chroma_syntax [ k ] = unit.chroma_syntax [ 0 ];
							unit.chroma_modes [ k ] = unit.chroma_modes [ 0 ];
						}
				} else if ( sps.chroma_array != 0 ) {
					unit.chroma_syntax [ 0 ] = hevc_read_chroma_mode ( decoder );
					unit.chroma_modes [ 0 ] = hevc_chroma_from ( decoder, unit.chroma_syntax [ 0 ], unit.luma_modes [ 0 ] );
				}
			}
		} else {
			int32_t half = size >> 1;
			int32_t quarter = size >> 2;
			bool first = false;
			bool other = false;

			switch ( unit.part ) {
				case 0:
					if ( !hevc_prediction_unit ( decoder, unit, x0, y0, size, size, 0, first ) )
						return false;

					break;
				case 1:
					if ( !hevc_prediction_unit ( decoder, unit, x0, y0, size, half, 0, first ) || !hevc_prediction_unit ( decoder, unit, x0, y0 + half, size, half, 1, other ) )
						return false;

					break;
				case 2:
					if ( !hevc_prediction_unit ( decoder, unit, x0, y0, half, size, 0, first ) || !hevc_prediction_unit ( decoder, unit, x0 + half, y0, half, size, 1, other ) )
						return false;

					break;
				case 4:
					if ( !hevc_prediction_unit ( decoder, unit, x0, y0, size, quarter, 0, first ) || !hevc_prediction_unit ( decoder, unit, x0, y0 + quarter, size, size - quarter, 1, other ) )
						return false;

					break;
				case 5:
					if ( !hevc_prediction_unit ( decoder, unit, x0, y0, size, size - quarter, 0, first ) || !hevc_prediction_unit ( decoder, unit, x0, y0 + size - quarter, size, quarter, 1, other ) )
						return false;

					break;
				case 6:
					if ( !hevc_prediction_unit ( decoder, unit, x0, y0, quarter, size, 0, first ) || !hevc_prediction_unit ( decoder, unit, x0 + quarter, y0, size - quarter, size, 1, other ) )
						return false;

					break;
				case 7:
					if ( !hevc_prediction_unit ( decoder, unit, x0, y0, size - quarter, size, 0, first ) || !hevc_prediction_unit ( decoder, unit, x0 + size - quarter, y0, quarter, size, 1, other ) )
						return false;

					break;
				default:
					for ( int32_t k = 0; k < 4; k++ )
						if ( !hevc_prediction_unit ( decoder, unit, x0 + ( k & 1 ) * half, y0 + ( k >> 1 ) * half, half, half, k, k == 0 ? first : other ) )
							return false;

					break;
			}

			merged = first;
		}

		if ( !unit.pcm ) {
			bool coded = true;

			if ( !unit.intra && !( unit.part == 0 && merged ) )
				coded = hevc_bin ( decoder, hevc_no_residual ) != 0;

			if ( coded ) {
				int32_t top_depth = unit.intra ? sps.depth_intra + ( unit.part == 3 ? 1 : 0 ) : sps.depth_inter;
				bool none [ 2 ] = { };

				if ( !hevc_transform_tree ( decoder, unit, x0, y0, x0, y0, log2, 0, 0, top_depth, none, none ) )
					return false;
			}
		}
	}

	if ( !slice.deblock_off && !unit.intra ) {
		int32_t half = size >> 1;
		int32_t quarter = size >> 2;

		switch ( unit.part ) {
			case 1:
				hevc_mark_edge ( decoder, false, x0, y0 + half, size, 1 );
				break;
			case 2:
				hevc_mark_edge ( decoder, true, x0 + half, y0, size, 1 );
				break;
			case 3:
				hevc_mark_edge ( decoder, false, x0, y0 + half, size, 1 );
				hevc_mark_edge ( decoder, true, x0 + half, y0, size, 1 );
				break;
			case 4:
				hevc_mark_edge ( decoder, false, x0, y0 + quarter, size, 1 );
				break;
			case 5:
				hevc_mark_edge ( decoder, false, x0, y0 + size - quarter, size, 1 );
				break;
			case 6:
				hevc_mark_edge ( decoder, true, x0 + quarter, y0, size, 1 );
				break;
			case 7:
				hevc_mark_edge ( decoder, true, x0 + size - quarter, y0, size, 1 );
				break;
			default:
				break;
		}
	}

	for ( int32_t j = y0; j < y0 + size && j < sps.height; j += 4 )
		for ( int32_t i = x0; i < x0 + size && i < sps.width; i += 4 )
			hevc_cell_at ( decoder, i, j ).qp = static_cast < int8_t > ( unit.qp );

	decoder.last_qp = unit.qp;

	return !decoder.corrupt;
}

bool media::hevc_coding_quadtree ( hevc_decoder& decoder, int32_t x0, int32_t y0, int32_t log2, int32_t depth ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_pps& pps = *decoder.pps;
	int32_t size = 1 << log2;
	bool split = false;

	if ( x0 + size <= sps.width && y0 + size <= sps.height && log2 > sps.log2_min_cb ) {
		int32_t increment = 0;

		if ( hevc_available ( decoder, x0, y0, x0 - 1, y0 ) && hevc_cell_at ( decoder, x0 - 1, y0 ).depth > depth )
			increment++;

		if ( hevc_available ( decoder, x0, y0, x0, y0 - 1 ) && hevc_cell_at ( decoder, x0, y0 - 1 ).depth > depth )
			increment++;

		split = hevc_bin ( decoder, hevc_split_cu + increment ) != 0;
	} else {
		split = log2 > sps.log2_min_cb;
	}

	if ( log2 >= sps.log2_ctb - pps.qp_delta_depth )
		hevc_start_group ( decoder, x0, y0 );

	if ( decoder.slice.chroma_qp_offsets && log2 >= sps.log2_ctb - pps.chroma_qp_depth )
		decoder.chroma_offset_coded = false;

	if ( !split )
		return hevc_coding_unit ( decoder, x0, y0, log2, depth );

	int32_t half = size >> 1;

	for ( int32_t k = 0; k < 4; k++ ) {
		int32_t x = x0 + ( k & 1 ) * half;
		int32_t y = y0 + ( k >> 1 ) * half;

		if ( x < sps.width && y < sps.height )
			if ( !hevc_coding_quadtree ( decoder, x, y, log2 - 1, depth + 1 ) )
				return false;
	}

	return true;
}

void media::hevc_pick_contexts ( hevc_decoder& decoder, int32_t ts, bool slice_start ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_pps& pps = *decoder.pps;
	int32_t rs = decoder.ts_to_rs [ ts ];
	bool tile_start = ts == 0 || decoder.tile_id [ ts ] != decoder.tile_id [ ts - 1 ];
	bool row_start = pps.wpp && ( rs % sps.ctb_cols == 0 || decoder.tile_id [ ts ] != decoder.tile_id [ decoder.rs_to_ts [ rs - 1 ] ] );

	if ( tile_start || row_start )
		decoder.last_qp = decoder.slice.qp;

	if ( tile_start ) {
		hevc_init_contexts ( decoder );

		return;
	}

	if ( row_start ) {
		int32_t x = ( rs % sps.ctb_cols ) << sps.log2_ctb;
		int32_t y = ( rs / sps.ctb_cols ) << sps.log2_ctb;

		if ( hevc_available ( decoder, x, y, x + ( 1 << sps.log2_ctb ), y - ( 1 << sps.log2_ctb ) ) ) {
			for ( int32_t i = 0; i < hevc_contexts; i++ )
				decoder.cabac.states [ i ] = decoder.wpp_states [ i ];

			for ( int32_t i = 0; i < 4; i++ )
				decoder.stats [ i ] = decoder.wpp_stats [ i ];
		} else {
			hevc_init_contexts ( decoder );
		}

		return;
	}

	if ( slice_start ) {
		if ( decoder.slice.dependent ) {
			for ( int32_t i = 0; i < hevc_contexts; i++ )
				decoder.cabac.states [ i ] = decoder.ds_states [ i ];

			for ( int32_t i = 0; i < 4; i++ )
				decoder.stats [ i ] = decoder.ds_stats [ i ];
		} else {
			hevc_init_contexts ( decoder );
		}
	}
}

bool media::hevc_slice_data ( hevc_decoder& decoder, const uint8_t* data, int64_t size ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_pps& pps = *decoder.pps;
	hevc_slice& slice = decoder.slice;
	int32_t total = sps.ctb_cols * sps.ctb_rows;
	int32_t ts = decoder.rs_to_ts [ slice.address ];
	bool start = true;

	if ( !slice.dependent ) {
		decoder.last_qp = slice.qp;
		decoder.cu_cb_offset = 0;
		decoder.cu_cr_offset = 0;
	}

	hevc_filter_slice filter;

	filter.deblock_off = slice.deblock_off;
	filter.beta_offset = slice.beta_offset;
	filter.tc_offset = slice.tc_offset;
	filter.across = slice.filter_across_slices;
	filter.address_rs = slice.address_rs;
	decoder.filters.push ( filter );

	int32_t filter_index = decoder.filters.count ( ) - 1;

	avc_cabac_start ( decoder.cabac, data, size, slice.data_at );

	while ( ts < total ) {
		int32_t rs = decoder.ts_to_rs [ ts ];

		decoder.ctb_addr_ts = ts;
		decoder.ctb_addr_rs = rs;
		decoder.ctb_slice_rs [ rs ] = slice.address_rs;
		decoder.ctb_slice [ rs ] = filter_index;
		hevc_pick_contexts ( decoder, ts, start );
		start = false;

		int32_t rx = rs % sps.ctb_cols;
		int32_t ry = rs / sps.ctb_cols;

		if ( slice.sao_luma || slice.sao_chroma )
			hevc_sao_syntax ( decoder, rx, ry );
		else
			decoder.sao [ rs ] = hevc_sao ( );

		if ( !hevc_coding_quadtree ( decoder, rx << sps.log2_ctb, ry << sps.log2_ctb, sps.log2_ctb, 0 ) )
			return false;

		bool end = avc_terminate ( decoder.cabac ) != 0;

		if ( pps.wpp && ( rs % sps.ctb_cols == 1 || ( rs > 1 && rs % sps.ctb_cols >= 2 && decoder.tile_id [ ts ] != decoder.tile_id [ decoder.rs_to_ts [ rs - 2 ] ] ) || ( sps.ctb_cols == 1 ) ) ) {
			for ( int32_t i = 0; i < hevc_contexts; i++ )
				decoder.wpp_states [ i ] = decoder.cabac.states [ i ];

			for ( int32_t i = 0; i < 4; i++ )
				decoder.wpp_stats [ i ] = decoder.stats [ i ];
		}

		ts++;

		if ( end ) {
			if ( pps.dependent_slices ) {
				for ( int32_t i = 0; i < hevc_contexts; i++ )
					decoder.ds_states [ i ] = decoder.cabac.states [ i ];

				for ( int32_t i = 0; i < 4; i++ )
					decoder.ds_stats [ i ] = decoder.stats [ i ];
			}

			return true;
		}

		if ( ts >= total )
			return false;

		int32_t next = decoder.ts_to_rs [ ts ];
		bool new_tile = pps.tiles && decoder.tile_id [ ts ] != decoder.tile_id [ ts - 1 ];
		bool new_row = pps.wpp && ( next % sps.ctb_cols == 0 || decoder.tile_id [ ts ] != decoder.tile_id [ decoder.rs_to_ts [ next - 1 ] ] );

		if ( new_tile || new_row ) {
			if ( !avc_terminate ( decoder.cabac ) )
				return false;

			int64_t aligned = ( decoder.cabac.at + 7 ) & ~static_cast < int64_t > ( 7 );

			avc_cabac_start ( decoder.cabac, data, size, aligned );
		}
	}

	return false;
}