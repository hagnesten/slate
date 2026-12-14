#include "media/video/av1/av1_decode/av1_decode.h"
#include "media/video/av1/av1_obu/av1_obu.h"
#include "media/video/av1/av1_cdf/av1_cdf.h"
#include "media/video/av1/av1_block/av1_block.h"
#include "media/video/av1/av1_recon/av1_recon.h"
#include "media/video/av1/av1_mvs/av1_mvs.h"
#include "media/video/av1/av1_restore/av1_restore.h"
#include "media/video/av1/av1_deblock/av1_deblock.h"
#include "media/video/av1/av1_cdef/av1_cdef.h"
#include "media/video/av1/av1_superres/av1_superres.h"
#include "media/video/av1/av1_grain/av1_grain.h"
#include "media/video/av1/av1_lookup/av1_lookup.h"
#include "base/digest/digest.h"
#include "base/math/math.h"
#include "host/threads/threads.h"

int32_t media::av1_align ( int32_t value, int32_t to ) {
	return ( value + to - 1 ) / to * to;
}

void media::av1_alloc_planes ( av1_frame& frame, int32_t width, int32_t height, int32_t alloc_width, int32_t alloc_height, int32_t depth, int32_t sub_x, int32_t sub_y, bool mono ) {
	int32_t planes = mono ? 1 : 3;

	frame.depth = depth;
	frame.sub_x = sub_x;
	frame.sub_y = sub_y;
	frame.mono = mono;

	for ( int32_t plane = 0; plane < 3; plane++ ) {
		if ( plane >= planes ) {
			frame.planes [ plane ].clear ( );
			frame.stride [ plane ] = 0;
			frame.plane_width [ plane ] = 0;
			frame.plane_height [ plane ] = 0;

			continue;
		}

		int32_t sx = plane ? sub_x : 0;
		int32_t sy = plane ? sub_y : 0;
		int32_t stride = alloc_width >> sx;
		int32_t rows = alloc_height >> sy;

		frame.stride [ plane ] = stride;
		frame.plane_width [ plane ] = ( width + sx ) >> sx;
		frame.plane_height [ plane ] = ( height + sy ) >> sy;
		frame.planes [ plane ].resize ( stride * rows );
	}
}

void media::av1_copy_frame ( av1_frame& into, const av1_frame& from ) {
	for ( int32_t plane = 0; plane < 3; plane++ ) {
		into.planes [ plane ].resize ( from.planes [ plane ].count ( ) );

		const uint16_t* source = from.planes [ plane ].data ( );
		uint16_t* target = into.planes [ plane ].data ( );

		for ( int32_t i = 0; i < from.planes [ plane ].count ( ); i++ )
			target [ i ] = source [ i ];

		into.stride [ plane ] = from.stride [ plane ];
		into.plane_width [ plane ] = from.plane_width [ plane ];
		into.plane_height [ plane ] = from.plane_height [ plane ];
	}

	into.width = from.width;
	into.height = from.height;
	into.upscaled_width = from.upscaled_width;
	into.render_width = from.render_width;
	into.render_height = from.render_height;
	into.depth = from.depth;
	into.sub_x = from.sub_x;
	into.sub_y = from.sub_y;
	into.mono = from.mono;
	into.matrix = from.matrix;
	into.full_range = from.full_range;
}

int32_t media::av1_free_slot ( const av1_decoder& decoder ) {
	for ( int32_t slot = 0; slot < av1_pool_size; slot++ ) {
		bool used = slot == decoder.output && !decoder.output_grain;

		for ( int32_t i = 0; i < 8 && !used; i++ )
			if ( decoder.ref_map [ i ] == slot )
				used = true;

		if ( !used )
			return slot;
	}

	return -1;
}

bool media::av1_setup_frame ( av1_decoder& decoder ) {
	const av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;
	int32_t slot = av1_free_slot ( decoder );

	if ( slot < 0 )
		return false;

	decoder.current = slot;

	av1_frame& frame = decoder.pool [ slot ];
	int32_t alloc_width = av1_align ( base::most ( header.mi_cols * 4, header.upscaled_width ), 128 ) + 32;
	int32_t alloc_height = av1_align ( header.mi_rows * 4, 128 ) + 32;

	av1_alloc_planes ( frame, header.width, header.height, alloc_width, alloc_height, sequence.depth, sequence.sub_x, sequence.sub_y, sequence.mono );
	frame.width = header.width;
	frame.height = header.height;
	frame.upscaled_width = header.upscaled_width;
	frame.render_width = header.render_width;
	frame.render_height = header.render_height;
	frame.mi_cols = header.mi_cols;
	frame.mi_rows = header.mi_rows;
	frame.frame_type = header.frame_type;
	frame.order_hint = header.order_hint;
	frame.showable = header.showable;
	frame.frame_id = header.frame_id;
	frame.matrix = sequence.matrix;
	frame.full_range = sequence.full_range;
	frame.mf_refs.clear ( );
	frame.mf_mvs.clear ( );

	for ( int32_t i = 0; i < 8; i++ )
		frame.saved_order_hints [ i ] = header.order_hints [ i ];

	int32_t mi_count = header.mi_rows * header.mi_cols;
	int32_t cols_aligned = av1_align ( header.mi_cols, 32 ) + 32;
	int32_t rows_aligned = av1_align ( header.mi_rows, 32 ) + 32;

	decoder.mis.resize ( mi_count );

	for ( int32_t i = 0; i < mi_count; i++ )
		decoder.mis [ i ] = av1_mi ( );

	decoder.tx_types.resize ( mi_count );
	decoder.segment_map.resize ( mi_count );
	decoder.mi_palette.resize ( mi_count * 16 );

	for ( int32_t i = 0; i < mi_count; i++ ) {
		decoder.tx_types [ i ] = 0;
		decoder.segment_map [ i ] = 0;
	}

	decoder.prev_segments.clear ( );

	if ( header.primary_ref != 7 ) {
		int32_t previous = decoder.ref_map [ header.ref_idx [ header.primary_ref ] ];

		if ( previous >= 0 && decoder.pool [ previous ].mi_rows == header.mi_rows && decoder.pool [ previous ].mi_cols == header.mi_cols && decoder.pool [ previous ].segment_ids.count ( ) == mi_count )
			decoder.prev_segments.assign ( decoder.pool [ previous ].segment_ids );
	}

	if ( decoder.prev_segments.empty ( ) ) {
		decoder.prev_segments.resize ( mi_count );

		for ( int32_t i = 0; i < mi_count; i++ )
			decoder.prev_segments [ i ] = 0;
	}

	decoder.cdef_cols = ( header.mi_cols + 15 ) >> 4;
	decoder.cdef_idx.resize ( decoder.cdef_cols * ( ( header.mi_rows + 15 ) >> 4 ) );

	for ( int32_t i = 0; i < decoder.cdef_idx.count ( ); i++ )
		decoder.cdef_idx [ i ] = -1;

	for ( int32_t plane = 0; plane < 3; plane++ ) {
		int32_t sx = plane ? sequence.sub_x : 0;
		int32_t sy = plane ? sequence.sub_y : 0;

		decoder.lf_stride [ plane ] = cols_aligned >> sx;
		decoder.lf_tx_sizes [ plane ].resize ( ( cols_aligned >> sx ) * ( rows_aligned >> sy ) );

		for ( int32_t i = 0; i < decoder.lf_tx_sizes [ plane ].count ( ); i++ )
			decoder.lf_tx_sizes [ plane ] [ i ] = 0;
	}

	av1_restore_setup ( decoder );

	if ( header.use_ref_mvs )
		av1_motion_field ( decoder );
	else {
		decoder.motion_field.clear ( );
		decoder.motion_offset.clear ( );
	}

	decoder.saved_cdfs = decoder.frame_cdfs;
	decoder.tile_num = 0;

	return true;
}

void media::av1_clear_above ( av1_decoder& decoder, av1_lane& lane ) {
	for ( int32_t plane = 0; plane < 3; plane++ ) {
		for ( int32_t i = 0; i < lane.above_level [ plane ].count ( ); i++ ) {
			lane.above_level [ plane ] [ i ] = 0;
			lane.above_dc [ plane ] [ i ] = 0;
		}
	}

	for ( int32_t i = 0; i < lane.above_seg_pred.count ( ); i++ )
		lane.above_seg_pred [ i ] = 0;
}

void media::av1_clear_left ( av1_decoder& decoder, av1_lane& lane ) {
	for ( int32_t plane = 0; plane < 3; plane++ ) {
		for ( int32_t i = 0; i < lane.left_level [ plane ].count ( ); i++ ) {
			lane.left_level [ plane ] [ i ] = 0;
			lane.left_dc [ plane ] [ i ] = 0;
		}
	}

	for ( int32_t i = 0; i < lane.left_seg_pred.count ( ); i++ )
		lane.left_seg_pred [ i ] = 0;
}

void media::av1_clear_cdef ( av1_decoder& decoder, int32_t row, int32_t col ) {
	int32_t r = row >> 4;
	int32_t c = col >> 4;
	int32_t span = decoder.sequence.use_128 ? 2 : 1;
	int32_t rows = decoder.cdef_idx.count ( ) / base::most ( decoder.cdef_cols, 1 );

	for ( int32_t y = r; y < r + span && y < rows; y++ )
		for ( int32_t x = c; x < c + span && x < decoder.cdef_cols; x++ )
			decoder.cdef_idx [ y * decoder.cdef_cols + x ] = -1;
}

bool media::av1_decode_tile ( av1_decoder& decoder, av1_lane& lane ) {
	const av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;
	int32_t tile_row = lane.tile / header.tile_cols;
	int32_t tile_col = lane.tile % header.tile_cols;

	lane.corrupt = false;
	lane.tile_row_start = header.row_starts [ tile_row ];
	lane.tile_row_end = header.row_starts [ tile_row + 1 ];
	lane.tile_col_start = header.col_starts [ tile_col ];
	lane.tile_col_end = header.col_starts [ tile_col + 1 ];
	lane.current_q = header.base_q;

	for ( int32_t i = 0; i < 4; i++ )
		lane.delta_lf [ i ] = 0;

	lane.cdfs = decoder.frame_cdfs;
	av1_symbol_start ( lane.symbols, lane.data, lane.size, !header.disable_cdf_update );
	av1_clear_above ( decoder, lane );
	av1_restore_reset ( decoder, lane );

	int32_t sb_size = sequence.use_128 ? av1_block_128x128 : av1_block_64x64;
	int32_t sb4 = av1_block_wide [ sb_size ] >> 2;

	for ( int32_t row = lane.tile_row_start; row < lane.tile_row_end; row += sb4 ) {
		av1_clear_left ( decoder, lane );

		for ( int32_t col = lane.tile_col_start; col < lane.tile_col_end; col += sb4 ) {
			lane.read_deltas = header.delta_q_present;
			av1_clear_cdef ( decoder, row, col );
			av1_clear_decoded ( decoder, lane, row, col, sb4 );
			av1_read_lr ( decoder, lane, row, col, sb_size );
			av1_decode_partition ( decoder, lane, row, col, sb_size );

			if ( lane.corrupt )
				return false;
		}
	}

	return true;
}

void media::av1_tile_lanes ( void* context, int32_t first, int32_t last ) {
	av1_decoder& decoder = *static_cast < av1_tile_job* > ( context )->decoder;

	for ( int32_t i = first; i < last; i++ )
		av1_decode_tile ( decoder, decoder.lanes [ i ] );
}

void media::av1_lane_size ( av1_decoder& decoder, av1_lane& lane ) {
	int32_t cols_aligned = av1_align ( decoder.header.mi_cols, 32 ) + 32;
	int32_t rows_aligned = av1_align ( decoder.header.mi_rows, 32 ) + 32;

	for ( int32_t plane = 0; plane < 3; plane++ ) {
		lane.above_level [ plane ].resize ( cols_aligned );
		lane.above_dc [ plane ].resize ( cols_aligned );
		lane.left_level [ plane ].resize ( rows_aligned );
		lane.left_dc [ plane ].resize ( rows_aligned );
	}

	lane.above_seg_pred.resize ( cols_aligned );
	lane.left_seg_pred.resize ( rows_aligned );
}

bool media::av1_tile_group ( av1_decoder& decoder, const uint8_t* data, int64_t size ) {
	const av1_header& header = decoder.header;
	int32_t count = header.tile_cols * header.tile_rows;
	base::bits_in from;
	int32_t start = 0;
	int32_t end = count - 1;

	from.data = data;
	from.size = size;

	if ( count > 1 && base::bits_take ( from, 1 ) ) {
		int32_t bits = header.tile_cols_log2 + header.tile_rows_log2;

		start = static_cast < int32_t > ( base::bits_take ( from, bits ) );
		end = static_cast < int32_t > ( base::bits_take ( from, bits ) );
	}

	int64_t offset = ( from.at + 7 ) >> 3;

	if ( from.failed || end >= count || start > end )
		return false;

	if ( decoder.lanes.count ( ) < end - start + 1 )
		decoder.lanes.resize ( end - start + 1 );

	for ( int32_t tile = start; tile <= end; tile++ ) {
		int64_t tile_size = size - offset;

		if ( tile != end ) {
			if ( offset + header.tile_size_bytes > size )
				return false;

			tile_size = 0;

			for ( int32_t i = 0; i < header.tile_size_bytes; i++ )
				tile_size |= static_cast < int64_t > ( data [ offset + i ] ) << ( 8 * i );

			tile_size += 1;
			offset += header.tile_size_bytes;
		}

		if ( tile_size <= 0 || offset + tile_size > size )
			return false;

		av1_lane& lane = decoder.lanes [ tile - start ];

		av1_lane_size ( decoder, lane );
		lane.data = data + offset;
		lane.size = tile_size;
		lane.tile = tile;
		offset += tile_size;
	}

	av1_tile_job job;

	job.decoder = &decoder;
	host::share_each ( av1_tile_lanes, &job, end - start + 1 );

	for ( int32_t tile = start; tile <= end; tile++ ) {
		const av1_lane& lane = decoder.lanes [ tile - start ];

		if ( lane.corrupt ) {
			decoder.corrupt = true;

			return false;
		}

		if ( tile == header.context_tile )
			decoder.saved_cdfs = lane.cdfs;
	}

	if ( end == count - 1 ) {
		if ( !header.disable_frame_end_update ) {
			decoder.frame_cdfs = decoder.saved_cdfs;
			av1_reset_counts ( decoder.frame_cdfs );
		}

		av1_finish_frame ( decoder );
		decoder.seen_header = false;
	}

	return true;
}

void media::av1_post_filters ( av1_decoder& decoder ) {
	const av1_header& header = decoder.header;

	if ( header.allow_intrabc )
		return;

	if ( ( header.loop.level [ 0 ] || header.loop.level [ 1 ] ) && ( decoder.filters & 1 ) )
		av1_deblock_frame ( decoder );

	bool cdef = decoder.sequence.cdef && !header.coded_lossless && !header.allow_intrabc && ( decoder.filters & 2 );
	bool restore = header.uses_lr && ( decoder.filters & 4 );
	av1_frame& frame = decoder.pool [ decoder.current ];
	av1_frame& before = decoder.work [ 0 ];

	if ( restore || cdef )
		av1_copy_frame ( before, frame );

	if ( cdef )
		av1_cdef_frame ( decoder, before, frame );

	if ( header.superres ) {
		av1_superres_frame ( decoder, frame );

		if ( restore )
			av1_superres_frame ( decoder, before );
	}

	if ( restore )
		av1_restore_frame ( decoder, before, frame );
}

void media::av1_update_refs ( av1_decoder& decoder, int32_t slot ) {
	const av1_header& header = decoder.header;

	for ( int32_t i = 0; i < 8; i++ ) {
		if ( !( ( header.refresh >> i ) & 1 ) )
			continue;

		decoder.ref_map [ i ] = slot;
		decoder.ref_valid [ i ] = true;
	}
}

void media::av1_finish_frame ( av1_decoder& decoder ) {
	const av1_header& header = decoder.header;
	av1_frame& frame = decoder.pool [ decoder.current ];

	av1_post_filters ( decoder );
	av1_store_motion ( decoder );

	int32_t mi_count = header.mi_rows * header.mi_cols;

	frame.segment_ids.resize ( mi_count );

	bool copied = header.segments.enabled && !header.segments.update_map && decoder.prev_segments.count ( ) == mi_count;

	for ( int32_t i = 0; i < mi_count; i++ )
		frame.segment_ids [ i ] = copied ? decoder.prev_segments [ i ] : header.segments.enabled ? decoder.segment_map [ i ] : 0;

	frame.cdfs = decoder.frame_cdfs;
	frame.loop = header.loop;
	frame.segments = header.segments;
	frame.grain = header.grain;

	for ( int32_t ref = 0; ref < 8; ref++ )
		for ( int32_t i = 0; i < 6; i++ )
			frame.gm_params [ ref ] [ i ] = header.gm_params [ ref ] [ i ];

	av1_update_refs ( decoder, decoder.current );

	if ( header.show )
		av1_set_output ( decoder, decoder.current );
}

bool media::av1_show_existing ( av1_decoder& decoder ) {
	av1_header& header = decoder.header;
	int32_t slot = decoder.ref_map [ header.existing_slot ];

	if ( slot < 0 )
		return false;

	header.grain = decoder.pool [ slot ].grain;

	if ( decoder.sequence.film_grain && header.grain.apply )
		header.grain.update = true;

	if ( decoder.pool [ slot ].frame_type == av1_key_frame ) {
		const av1_frame& frame = decoder.pool [ slot ];

		header.refresh = 255;
		header.order_hint = frame.order_hint;

		for ( int32_t i = 0; i < 8; i++ )
			header.order_hints [ i ] = frame.saved_order_hints [ i ];

		decoder.frame_cdfs = frame.cdfs;
		header.loop = frame.loop;
		header.segments = frame.segments;

		for ( int32_t ref = 0; ref < 8; ref++ )
			for ( int32_t i = 0; i < 6; i++ )
				header.gm_params [ ref ] [ i ] = frame.gm_params [ ref ] [ i ];

		av1_update_refs ( decoder, slot );
	}

	av1_set_output ( decoder, slot );

	return true;
}

void media::av1_set_output ( av1_decoder& decoder, int32_t slot ) {
	const av1_header& header = decoder.header;
	const av1_frame& frame = decoder.pool [ slot ];

	decoder.output = slot;
	decoder.output_grain = false;

	if ( decoder.sequence.film_grain && header.grain.apply ) {
		av1_copy_frame ( decoder.grained, frame );
		av1_apply_grain ( decoder, frame, decoder.grained );
		decoder.output_grain = true;
	}
}

bool media::av1_decode_unit ( av1_decoder& decoder, const uint8_t* data, int64_t size ) {
	int64_t at = 0;

	decoder.output = -1;
	decoder.output_grain = false;

	while ( at < size ) {
		base::bits_in from;

		from.data = data + at;
		from.size = size - at;

		if ( base::bits_take ( from, 1 ) )
			return false;

		int32_t type = static_cast < int32_t > ( base::bits_take ( from, 4 ) );
		bool extension = base::bits_take ( from, 1 ) != 0;
		bool has_size = base::bits_take ( from, 1 ) != 0;

		base::bits_skip ( from, 1 );

		int32_t temporal = 0;
		int32_t spatial = 0;

		if ( extension ) {
			temporal = static_cast < int32_t > ( base::bits_take ( from, 3 ) );
			spatial = static_cast < int32_t > ( base::bits_take ( from, 2 ) );
			base::bits_skip ( from, 3 );
		}

		int64_t payload = has_size ? av1_leb128 ( from ) : ( size - at ) - ( from.at >> 3 );
		int64_t header_bytes = from.at >> 3;

		if ( from.failed || payload < 0 || at + header_bytes + payload > size )
			return false;

		const uint8_t* body = data + at + header_bytes;

		at += header_bytes + payload;
		decoder.temporal_id = temporal;
		decoder.spatial_id = spatial;

		if ( type != 1 && extension && decoder.sequence.valid ) {
			int32_t idc = decoder.sequence.op_idc [ 0 ];

			if ( idc != 0 && ( !( ( idc >> temporal ) & 1 ) || !( ( idc >> ( spatial + 8 ) ) & 1 ) ) )
				continue;
		}

		base::bits_in bits;

		bits.data = body;
		bits.size = payload;

		switch ( type ) {
			case 1:
				if ( !av1_sequence_header ( decoder, bits ) )
					return false;

				break;
			case 2:
				decoder.seen_header = false;
				break;
			case 3:
			case 6:
			case 7: {
				if ( !decoder.sequence.valid )
					return false;

				if ( decoder.seen_header && type != 6 )
					break;

				if ( !av1_frame_header ( decoder, bits ) )
					return false;

				if ( decoder.header.show_existing ) {
					if ( !av1_show_existing ( decoder ) )
						return false;

					decoder.seen_header = false;

					break;
				}

				decoder.seen_header = true;

				if ( !av1_setup_frame ( decoder ) )
					return false;

				if ( type == 6 ) {
					int64_t used = ( bits.at + 7 ) >> 3;

					if ( !av1_tile_group ( decoder, body + used, payload - used ) )
						return false;

					decoder.seen_header = false;
				}

				break;
			}
			case 4:
				if ( !decoder.seen_header )
					return false;

				if ( !av1_tile_group ( decoder, body, payload ) )
					return false;

				break;
			default:
				break;
		}

		if ( decoder.corrupt )
			return false;
	}

	return true;
}

const media::av1_frame* media::av1_output ( const av1_decoder& decoder ) {
	if ( decoder.output < 0 )
		return nullptr;

	return decoder.output_grain ? &decoder.grained : &decoder.pool [ decoder.output ];
}

void media::av1_release ( av1_decoder& decoder ) {
	for ( int32_t slot = 0; slot < av1_pool_size; slot++ )
		for ( int32_t plane = 0; plane < 3; plane++ )
			decoder.pool [ slot ].planes [ plane ].wipe ( );

	for ( int32_t i = 0; i < 8; i++ )
		decoder.ref_map [ i ] = -1;

	decoder.output = -1;
}

void media::av1_frame_md5 ( const av1_frame& frame, uint8_t* digest ) {
	base::list < uint8_t > bytes;
	bool wide = frame.depth > 8;
	int32_t planes = frame.mono ? 1 : 3;

	for ( int32_t c = 0; c < planes; c++ ) {
		int32_t sx = c ? frame.sub_x : 0;
		int32_t sy = c ? frame.sub_y : 0;
		int32_t width = ( frame.upscaled_width + sx ) >> sx;
		int32_t height = ( frame.height + sy ) >> sy;

		for ( int32_t y = 0; y < height; y++ ) {
			for ( int32_t x = 0; x < width; x++ ) {
				uint16_t value = frame.planes [ c ] [ y * frame.stride [ c ] + x ];

				bytes.push ( static_cast < uint8_t > ( value & 255 ) );

				if ( wide )
					bytes.push ( static_cast < uint8_t > ( value >> 8 ) );
			}
		}
	}

	base::md5 ( bytes.data ( ), bytes.count ( ), digest );
}

void media::av1_to_rgba ( const av1_frame& frame, uint8_t* rgba ) {
	av1_rgba_job job;

	job.frame = &frame;
	job.rgba = rgba;
	host::share_rows ( av1_rgba_rows, &job, frame.height );
}

void media::av1_rgba_rows ( void* context, int32_t first, int32_t last ) {
	const av1_rgba_job& job = *static_cast < const av1_rgba_job* > ( context );
	const av1_frame& frame = *job.frame;
	uint8_t* rgba = job.rgba;
	int32_t width = frame.upscaled_width;
	int32_t height = frame.height;
	int32_t shift = frame.depth - 8;
	bool wide_gamut = frame.matrix == 1 || frame.matrix == 9 || ( frame.matrix == 2 && width >= 1280 );
	bool full = frame.full_range;
	int32_t red_v = wide_gamut ? ( full ? 103206 : 117489 ) : ( full ? 91881 : 104597 );
	int32_t green_u = wide_gamut ? ( full ? 12276 : 13975 ) : ( full ? 22554 : 25675 );
	int32_t green_v = wide_gamut ? ( full ? 30679 : 34925 ) : ( full ? 46802 : 53279 );
	int32_t blue_u = wide_gamut ? ( full ? 121609 : 138438 ) : ( full ? 116130 : 132201 );
	int32_t luma_scale = full ? 65536 : 76309;
	int32_t luma_offset = full ? 0 : 16;
	int32_t sx = frame.sub_x;
	int32_t sy = frame.sub_y;
	int32_t chroma_w = ( width + sx ) >> sx;
	int32_t chroma_h = ( height + sy ) >> sy;

	for ( int32_t y = first; y < last; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			int32_t chroma [ 2 ] = { };

			if ( !frame.mono ) {
				int32_t cx = x >> sx;
				int32_t cy = y >> sy;
				int32_t nx = base::clamp ( sx ? ( ( x & 1 ) ? cx + 1 : cx - 1 ) : cx, 0, chroma_w - 1 );
				int32_t ny = base::clamp ( sy ? ( ( y & 1 ) ? cy + 1 : cy - 1 ) : cy, 0, chroma_h - 1 );

				for ( int32_t k = 0; k < 2; k++ ) {
					const uint16_t* plane = frame.planes [ 1 + k ].data ( );
					int32_t pitch = frame.stride [ 1 + k ];
					int32_t value = ( 9 * plane [ cy * pitch + cx ] + 3 * plane [ cy * pitch + nx ] + 3 * plane [ ny * pitch + cx ] + plane [ ny * pitch + nx ] + 8 ) >> 4;

					chroma [ k ] = ( value >> shift ) - 128;
				}
			}

			int32_t l = ( ( frame.planes [ 0 ] [ y * frame.stride [ 0 ] + x ] >> shift ) - luma_offset ) * luma_scale;
			uint8_t* pixel = rgba + ( static_cast < int64_t > ( y ) * width + x ) * 4;

			pixel [ 0 ] = static_cast < uint8_t > ( base::clamp ( ( l + red_v * chroma [ 1 ] + 32768 ) >> 16, 0, 255 ) );
			pixel [ 1 ] = static_cast < uint8_t > ( base::clamp ( ( l - green_u * chroma [ 0 ] - green_v * chroma [ 1 ] + 32768 ) >> 16, 0, 255 ) );
			pixel [ 2 ] = static_cast < uint8_t > ( base::clamp ( ( l + blue_u * chroma [ 0 ] + 32768 ) >> 16, 0, 255 ) );
			pixel [ 3 ] = 255;
		}
	}
}