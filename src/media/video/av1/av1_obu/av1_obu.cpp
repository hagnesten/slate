#include "media/video/av1/av1_obu/av1_obu.h"
#include "media/video/av1/av1_cdf/av1_cdf.h"
#include "base/math/math.h"

uint32_t media::av1_leb128 ( base::bits_in& from ) {
	uint64_t value = 0;

	for ( int32_t i = 0; i < 8; i++ ) {
		uint32_t byte = base::bits_take ( from, 8 );

		value |= static_cast < uint64_t > ( byte & 0x7f ) << ( i * 7 );

		if ( !( byte & 0x80 ) )
			break;
	}

	return value > 0xffffffffull ? 0xffffffffu : static_cast < uint32_t > ( value );
}

uint32_t media::av1_uvlc ( base::bits_in& from ) {
	int32_t zeros = 0;

	while ( zeros < 32 && !from.failed && base::bits_take ( from, 1 ) == 0 )
		zeros++;

	if ( zeros >= 32 )
		return 0xffffffffu;

	return ( ( 1u << zeros ) - 1 ) + base::bits_take ( from, zeros );
}

int32_t media::av1_su ( base::bits_in& from, int32_t bits ) {
	int32_t value = static_cast < int32_t > ( base::bits_take ( from, bits ) );
	int32_t sign = 1 << ( bits - 1 );

	if ( value & sign )
		value -= 2 * sign;

	return value;
}

int32_t media::av1_ns ( base::bits_in& from, int32_t count ) {
	int32_t w = 0;

	while ( ( 1 << w ) <= count )
		w++;

	int32_t m = ( 1 << w ) - count;
	int32_t v = w > 1 ? static_cast < int32_t > ( base::bits_take ( from, w - 1 ) ) : 0;

	if ( v < m )
		return v;

	int32_t extra = static_cast < int32_t > ( base::bits_take ( from, 1 ) );

	return ( v << 1 ) - m + extra;
}

int32_t media::av1_relative_distance ( const av1_decoder& decoder, int32_t a, int32_t b ) {
	if ( !decoder.sequence.order_hint )
		return 0;

	int32_t diff = a - b;
	int32_t m = 1 << ( decoder.sequence.order_bits - 1 );

	return ( diff & ( m - 1 ) ) - ( diff & m );
}

int32_t media::av1_tile_log2 ( int32_t block, int32_t target ) {
	int32_t k = 0;

	while ( ( block << k ) < target )
		k++;

	return k;
}

bool media::av1_color_config ( av1_sequence& sequence, base::bits_in& from ) {
	bool high = base::bits_take ( from, 1 ) != 0;

	if ( sequence.profile == 2 && high )
		sequence.depth = base::bits_take ( from, 1 ) ? 12 : 10;
	else
		sequence.depth = high ? 10 : 8;

	sequence.mono = sequence.profile == 1 ? false : base::bits_take ( from, 1 ) != 0;

	if ( base::bits_take ( from, 1 ) ) {
		sequence.primaries = static_cast < int32_t > ( base::bits_take ( from, 8 ) );
		sequence.transfer = static_cast < int32_t > ( base::bits_take ( from, 8 ) );
		sequence.matrix = static_cast < int32_t > ( base::bits_take ( from, 8 ) );
	}

	if ( sequence.mono ) {
		sequence.full_range = base::bits_take ( from, 1 ) != 0;
		sequence.sub_x = 1;
		sequence.sub_y = 1;
		sequence.separate_uv = false;

		return !from.failed;
	}

	if ( sequence.primaries == 1 && sequence.transfer == 13 && sequence.matrix == 0 ) {
		sequence.full_range = true;
		sequence.sub_x = 0;
		sequence.sub_y = 0;
	} else {
		sequence.full_range = base::bits_take ( from, 1 ) != 0;

		if ( sequence.profile == 0 ) {
			sequence.sub_x = 1;
			sequence.sub_y = 1;
		} else if ( sequence.profile == 1 ) {
			sequence.sub_x = 0;
			sequence.sub_y = 0;
		} else if ( sequence.depth == 12 ) {
			sequence.sub_x = static_cast < int32_t > ( base::bits_take ( from, 1 ) );
			sequence.sub_y = sequence.sub_x ? static_cast < int32_t > ( base::bits_take ( from, 1 ) ) : 0;
		} else {
			sequence.sub_x = 1;
			sequence.sub_y = 0;
		}

		if ( sequence.sub_x && sequence.sub_y )
			base::bits_skip ( from, 2 );
	}

	sequence.separate_uv = base::bits_take ( from, 1 ) != 0;

	return !from.failed;
}

bool media::av1_sequence_header ( av1_decoder& decoder, base::bits_in& from ) {
	av1_sequence sequence;

	sequence.profile = static_cast < int32_t > ( base::bits_take ( from, 3 ) );
	sequence.still = base::bits_take ( from, 1 ) != 0;
	sequence.reduced = base::bits_take ( from, 1 ) != 0;

	if ( sequence.profile > 2 )
		return false;

	if ( sequence.reduced ) {
		base::bits_skip ( from, 5 );
	} else {
		sequence.timing_info = base::bits_take ( from, 1 ) != 0;

		int32_t buffer_delay_length = 0;

		if ( sequence.timing_info ) {
			base::bits_skip ( from, 32 );
			base::bits_skip ( from, 32 );
			sequence.equal_interval = base::bits_take ( from, 1 ) != 0;

			if ( sequence.equal_interval )
				av1_uvlc ( from );

			sequence.decoder_model = base::bits_take ( from, 1 ) != 0;

			if ( sequence.decoder_model ) {
				buffer_delay_length = static_cast < int32_t > ( base::bits_take ( from, 5 ) ) + 1;
				base::bits_skip ( from, 32 );
				sequence.removal_length = static_cast < int32_t > ( base::bits_take ( from, 5 ) ) + 1;
				sequence.presentation_length = static_cast < int32_t > ( base::bits_take ( from, 5 ) ) + 1;
			}
		}

		bool display_delay = base::bits_take ( from, 1 ) != 0;

		sequence.op_count = static_cast < int32_t > ( base::bits_take ( from, 5 ) ) + 1;

		for ( int32_t i = 0; i < sequence.op_count; i++ ) {
			sequence.op_idc [ i ] = static_cast < int32_t > ( base::bits_take ( from, 12 ) );

			int32_t level = static_cast < int32_t > ( base::bits_take ( from, 5 ) );

			if ( level > 7 )
				base::bits_skip ( from, 1 );

			if ( sequence.decoder_model ) {
				sequence.op_model [ i ] = base::bits_take ( from, 1 ) != 0;

				if ( sequence.op_model [ i ] ) {
					base::bits_skip ( from, buffer_delay_length );
					base::bits_skip ( from, buffer_delay_length );
					base::bits_skip ( from, 1 );
				}
			}

			if ( display_delay && base::bits_take ( from, 1 ) )
				base::bits_skip ( from, 4 );
		}
	}

	sequence.operating_idc = sequence.op_idc [ 0 ];
	sequence.width_bits = static_cast < int32_t > ( base::bits_take ( from, 4 ) ) + 1;
	sequence.height_bits = static_cast < int32_t > ( base::bits_take ( from, 4 ) ) + 1;
	sequence.max_width = static_cast < int32_t > ( base::bits_take ( from, sequence.width_bits ) ) + 1;
	sequence.max_height = static_cast < int32_t > ( base::bits_take ( from, sequence.height_bits ) ) + 1;

	if ( !sequence.reduced )
		sequence.frame_ids = base::bits_take ( from, 1 ) != 0;

	if ( sequence.frame_ids ) {
		sequence.delta_id_length = static_cast < int32_t > ( base::bits_take ( from, 4 ) ) + 2;
		sequence.id_length = static_cast < int32_t > ( base::bits_take ( from, 3 ) ) + 1 + sequence.delta_id_length;
	}

	sequence.use_128 = base::bits_take ( from, 1 ) != 0;
	sequence.filter_intra = base::bits_take ( from, 1 ) != 0;
	sequence.intra_edge = base::bits_take ( from, 1 ) != 0;

	if ( !sequence.reduced ) {
		sequence.interintra = base::bits_take ( from, 1 ) != 0;
		sequence.masked_compound = base::bits_take ( from, 1 ) != 0;
		sequence.warped_motion = base::bits_take ( from, 1 ) != 0;
		sequence.dual_filter = base::bits_take ( from, 1 ) != 0;
		sequence.order_hint = base::bits_take ( from, 1 ) != 0;

		if ( sequence.order_hint ) {
			sequence.jnt_comp = base::bits_take ( from, 1 ) != 0;
			sequence.ref_frame_mvs = base::bits_take ( from, 1 ) != 0;
		}

		sequence.screen_tools = base::bits_take ( from, 1 ) ? 2 : static_cast < int32_t > ( base::bits_take ( from, 1 ) );

		if ( sequence.screen_tools > 0 )
			sequence.integer_mv = base::bits_take ( from, 1 ) ? 2 : static_cast < int32_t > ( base::bits_take ( from, 1 ) );
		else
			sequence.integer_mv = 2;

		if ( sequence.order_hint )
			sequence.order_bits = static_cast < int32_t > ( base::bits_take ( from, 3 ) ) + 1;
	}

	sequence.superres = base::bits_take ( from, 1 ) != 0;
	sequence.cdef = base::bits_take ( from, 1 ) != 0;
	sequence.restoration = base::bits_take ( from, 1 ) != 0;

	if ( !av1_color_config ( sequence, from ) )
		return false;

	sequence.film_grain = base::bits_take ( from, 1 ) != 0;

	if ( from.failed || sequence.max_width > 65536 || sequence.max_height > 65536 )
		return false;

	sequence.valid = true;
	decoder.sequence = sequence;

	return true;
}

void media::av1_superres ( av1_decoder& decoder, base::bits_in& from ) {
	av1_header& header = decoder.header;

	header.superres = decoder.sequence.superres ? base::bits_take ( from, 1 ) != 0 : false;
	header.superres_denom = header.superres ? static_cast < int32_t > ( base::bits_take ( from, 3 ) ) + 9 : 8;
	header.upscaled_width = header.width;
	header.width = ( header.upscaled_width * 8 + header.superres_denom / 2 ) / header.superres_denom;
	header.mi_cols = 2 * ( ( header.width + 7 ) >> 3 );
	header.mi_rows = 2 * ( ( header.height + 7 ) >> 3 );
}

void media::av1_frame_size ( av1_decoder& decoder, base::bits_in& from ) {
	av1_header& header = decoder.header;

	if ( header.size_override ) {
		header.width = static_cast < int32_t > ( base::bits_take ( from, decoder.sequence.width_bits ) ) + 1;
		header.height = static_cast < int32_t > ( base::bits_take ( from, decoder.sequence.height_bits ) ) + 1;
	} else {
		header.width = decoder.sequence.max_width;
		header.height = decoder.sequence.max_height;
	}

	av1_superres ( decoder, from );
}

void media::av1_render_size ( av1_decoder& decoder, base::bits_in& from ) {
	av1_header& header = decoder.header;

	if ( base::bits_take ( from, 1 ) ) {
		header.render_width = static_cast < int32_t > ( base::bits_take ( from, 16 ) ) + 1;
		header.render_height = static_cast < int32_t > ( base::bits_take ( from, 16 ) ) + 1;
	} else {
		header.render_width = header.upscaled_width;
		header.render_height = header.height;
	}
}

void media::av1_size_with_refs ( av1_decoder& decoder, base::bits_in& from ) {
	av1_header& header = decoder.header;

	for ( int32_t i = 0; i < 7; i++ ) {
		if ( !base::bits_take ( from, 1 ) )
			continue;

		int32_t slot = decoder.ref_map [ header.ref_idx [ i ] ];

		if ( slot < 0 ) {
			decoder.corrupt = true;

			return;
		}

		const av1_frame& reference = decoder.pool [ slot ];

		header.upscaled_width = reference.upscaled_width;
		header.width = header.upscaled_width;
		header.height = reference.height;
		header.render_width = reference.render_width;
		header.render_height = reference.render_height;
		av1_superres ( decoder, from );

		return;
	}

	av1_frame_size ( decoder, from );
	av1_render_size ( decoder, from );
}

bool media::av1_tile_info ( av1_decoder& decoder, base::bits_in& from ) {
	av1_header& header = decoder.header;
	bool big = decoder.sequence.use_128;
	int32_t sb_cols = big ? ( header.mi_cols + 31 ) >> 5 : ( header.mi_cols + 15 ) >> 4;
	int32_t sb_rows = big ? ( header.mi_rows + 31 ) >> 5 : ( header.mi_rows + 15 ) >> 4;
	int32_t sb_shift = big ? 5 : 4;
	int32_t sb_size = sb_shift + 2;
	int32_t max_width_sb = 4096 >> sb_size;
	int32_t max_area_sb = ( 4096 * 2304 ) >> ( 2 * sb_size );
	int32_t min_cols_log2 = av1_tile_log2 ( max_width_sb, sb_cols );
	int32_t max_cols_log2 = av1_tile_log2 ( 1, base::least ( sb_cols, 64 ) );
	int32_t max_rows_log2 = av1_tile_log2 ( 1, base::least ( sb_rows, 64 ) );
	int32_t min_tiles_log2 = base::most ( min_cols_log2, av1_tile_log2 ( max_area_sb, sb_rows * sb_cols ) );

	if ( base::bits_take ( from, 1 ) ) {
		header.tile_cols_log2 = min_cols_log2;

		while ( header.tile_cols_log2 < max_cols_log2 && base::bits_take ( from, 1 ) )
			header.tile_cols_log2++;

		int32_t width_sb = ( sb_cols + ( 1 << header.tile_cols_log2 ) - 1 ) >> header.tile_cols_log2;
		int32_t i = 0;

		for ( int32_t start = 0; start < sb_cols && i < 64; start += width_sb )
			header.col_starts [ i++ ] = start << sb_shift;

		header.col_starts [ i ] = header.mi_cols;
		header.tile_cols = i;

		int32_t min_rows_log2 = base::most ( min_tiles_log2 - header.tile_cols_log2, 0 );

		header.tile_rows_log2 = min_rows_log2;

		while ( header.tile_rows_log2 < max_rows_log2 && base::bits_take ( from, 1 ) )
			header.tile_rows_log2++;

		int32_t height_sb = ( sb_rows + ( 1 << header.tile_rows_log2 ) - 1 ) >> header.tile_rows_log2;

		i = 0;

		for ( int32_t start = 0; start < sb_rows && i < 64; start += height_sb )
			header.row_starts [ i++ ] = start << sb_shift;

		header.row_starts [ i ] = header.mi_rows;
		header.tile_rows = i;
	} else {
		int32_t widest = 0;
		int32_t start = 0;
		int32_t i = 0;

		for ( ; start < sb_cols && i < 64; i++ ) {
			header.col_starts [ i ] = start << sb_shift;

			int32_t size = av1_ns ( from, base::least ( sb_cols - start, max_width_sb ) ) + 1;

			widest = base::most ( size, widest );
			start += size;
		}

		header.col_starts [ i ] = header.mi_cols;
		header.tile_cols = i;
		header.tile_cols_log2 = av1_tile_log2 ( 1, header.tile_cols );

		int32_t area = min_tiles_log2 > 0 ? ( sb_rows * sb_cols ) >> ( min_tiles_log2 + 1 ) : sb_rows * sb_cols;
		int32_t max_height_sb = base::most ( area / base::most ( widest, 1 ), 1 );

		start = 0;
		i = 0;

		for ( ; start < sb_rows && i < 64; i++ ) {
			header.row_starts [ i ] = start << sb_shift;

			int32_t size = av1_ns ( from, base::least ( sb_rows - start, max_height_sb ) ) + 1;

			start += size;
		}

		header.row_starts [ i ] = header.mi_rows;
		header.tile_rows = i;
		header.tile_rows_log2 = av1_tile_log2 ( 1, header.tile_rows );
	}

	if ( header.tile_cols_log2 > 0 || header.tile_rows_log2 > 0 ) {
		header.context_tile = static_cast < int32_t > ( base::bits_take ( from, header.tile_rows_log2 + header.tile_cols_log2 ) );
		header.tile_size_bytes = static_cast < int32_t > ( base::bits_take ( from, 2 ) ) + 1;
	} else {
		header.context_tile = 0;
	}

	return !from.failed && header.context_tile < header.tile_cols * header.tile_rows;
}

int32_t media::av1_delta_q ( base::bits_in& from ) {
	if ( base::bits_take ( from, 1 ) )
		return av1_su ( from, 7 );

	return 0;
}

void media::av1_quantization ( av1_decoder& decoder, base::bits_in& from ) {
	av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;

	header.base_q = static_cast < int32_t > ( base::bits_take ( from, 8 ) );

	for ( int32_t p = 0; p < 3; p++ )
		header.delta_q [ p ] [ 0 ] = header.delta_q [ p ] [ 1 ] = 0;

	header.delta_q [ 0 ] [ 0 ] = av1_delta_q ( from );

	if ( !sequence.mono ) {
		bool different = sequence.separate_uv ? base::bits_take ( from, 1 ) != 0 : false;

		header.delta_q [ 1 ] [ 0 ] = av1_delta_q ( from );
		header.delta_q [ 1 ] [ 1 ] = av1_delta_q ( from );

		if ( different ) {
			header.delta_q [ 2 ] [ 0 ] = av1_delta_q ( from );
			header.delta_q [ 2 ] [ 1 ] = av1_delta_q ( from );
		} else {
			header.delta_q [ 2 ] [ 0 ] = header.delta_q [ 1 ] [ 0 ];
			header.delta_q [ 2 ] [ 1 ] = header.delta_q [ 1 ] [ 1 ];
		}
	}

	header.qmatrix = base::bits_take ( from, 1 ) != 0;

	if ( header.qmatrix ) {
		header.qm [ 0 ] = static_cast < int32_t > ( base::bits_take ( from, 4 ) );
		header.qm [ 1 ] = static_cast < int32_t > ( base::bits_take ( from, 4 ) );
		header.qm [ 2 ] = sequence.separate_uv ? static_cast < int32_t > ( base::bits_take ( from, 4 ) ) : header.qm [ 1 ];
	}
}

void media::av1_segmentation_params ( av1_decoder& decoder, base::bits_in& from ) {
	constexpr int32_t feature_bits [ 8 ] = { 8, 6, 6, 6, 6, 3, 0, 0 };
	constexpr bool feature_signed [ 8 ] = { true, true, true, true, true, false, false, false };
	constexpr int32_t feature_max [ 8 ] = { 255, 63, 63, 63, 63, 7, 0, 0 };
	av1_header& header = decoder.header;
	av1_segmentation& segments = header.segments;

	segments.enabled = base::bits_take ( from, 1 ) != 0;

	if ( segments.enabled ) {
		bool update_data = true;

		if ( header.primary_ref == 7 ) {
			segments.update_map = true;
			segments.temporal = false;
		} else {
			segments.update_map = base::bits_take ( from, 1 ) != 0;
			segments.temporal = segments.update_map ? base::bits_take ( from, 1 ) != 0 : false;
			update_data = base::bits_take ( from, 1 ) != 0;
		}

		if ( update_data ) {
			for ( int32_t i = 0; i < 8; i++ ) {
				for ( int32_t j = 0; j < 8; j++ ) {
					int32_t value = 0;
					bool enabled = base::bits_take ( from, 1 ) != 0;

					segments.enabled_features [ i ] [ j ] = enabled;

					if ( enabled ) {
						if ( feature_signed [ j ] )
							value = base::clamp ( av1_su ( from, 1 + feature_bits [ j ] ), -feature_max [ j ], feature_max [ j ] );
						else
							value = base::clamp ( static_cast < int32_t > ( base::bits_take ( from, feature_bits [ j ] ) ), 0, feature_max [ j ] );
					}

					segments.data [ i ] [ j ] = value;
				}
			}
		}
	} else {
		for ( int32_t i = 0; i < 8; i++ ) {
			for ( int32_t j = 0; j < 8; j++ ) {
				segments.enabled_features [ i ] [ j ] = false;
				segments.data [ i ] [ j ] = 0;
			}
		}
	}

	segments.pre_skip = false;
	segments.last_active = 0;

	for ( int32_t i = 0; i < 8; i++ ) {
		for ( int32_t j = 0; j < 8; j++ ) {
			if ( segments.enabled_features [ i ] [ j ] ) {
				segments.last_active = i;

				if ( j >= 5 )
					segments.pre_skip = true;
			}
		}
	}
}

int32_t media::av1_qindex ( const av1_decoder& decoder, bool ignore_delta, int32_t segment, int32_t current ) {
	const av1_header& header = decoder.header;

	if ( header.segments.enabled && header.segments.enabled_features [ segment ] [ 0 ] ) {
		int32_t data = header.segments.data [ segment ] [ 0 ];
		int32_t q = header.base_q + data;

		if ( !ignore_delta && header.delta_q_present )
			q = current + data;

		return base::clamp ( q, 0, 255 );
	}

	if ( !ignore_delta && header.delta_q_present )
		return current;

	return header.base_q;
}

void media::av1_loop_filter_params ( av1_decoder& decoder, base::bits_in& from ) {
	av1_header& header = decoder.header;
	av1_loop_params& loop = header.loop;

	if ( header.coded_lossless || header.allow_intrabc ) {
		loop.level [ 0 ] = 0;
		loop.level [ 1 ] = 0;
		loop.ref_deltas [ 0 ] = 1;
		loop.ref_deltas [ 1 ] = 0;
		loop.ref_deltas [ 2 ] = 0;
		loop.ref_deltas [ 3 ] = 0;
		loop.ref_deltas [ 4 ] = -1;
		loop.ref_deltas [ 5 ] = 0;
		loop.ref_deltas [ 6 ] = -1;
		loop.ref_deltas [ 7 ] = -1;
		loop.mode_deltas [ 0 ] = 0;
		loop.mode_deltas [ 1 ] = 0;

		return;
	}

	loop.level [ 0 ] = static_cast < int32_t > ( base::bits_take ( from, 6 ) );
	loop.level [ 1 ] = static_cast < int32_t > ( base::bits_take ( from, 6 ) );
	loop.level [ 2 ] = 0;
	loop.level [ 3 ] = 0;

	if ( !decoder.sequence.mono && ( loop.level [ 0 ] || loop.level [ 1 ] ) ) {
		loop.level [ 2 ] = static_cast < int32_t > ( base::bits_take ( from, 6 ) );
		loop.level [ 3 ] = static_cast < int32_t > ( base::bits_take ( from, 6 ) );
	}

	loop.sharpness = static_cast < int32_t > ( base::bits_take ( from, 3 ) );
	loop.delta_enabled = base::bits_take ( from, 1 ) != 0;

	if ( loop.delta_enabled && base::bits_take ( from, 1 ) ) {
		for ( int32_t i = 0; i < 8; i++ )
			if ( base::bits_take ( from, 1 ) )
				loop.ref_deltas [ i ] = av1_su ( from, 7 );

		for ( int32_t i = 0; i < 2; i++ )
			if ( base::bits_take ( from, 1 ) )
				loop.mode_deltas [ i ] = av1_su ( from, 7 );
	}
}

void media::av1_cdef_params ( av1_decoder& decoder, base::bits_in& from ) {
	av1_header& header = decoder.header;

	header.cdef_bits = 0;
	header.cdef_damping = 3;

	for ( int32_t i = 0; i < 8; i++ ) {
		header.cdef_y [ i ] [ 0 ] = header.cdef_y [ i ] [ 1 ] = 0;
		header.cdef_uv [ i ] [ 0 ] = header.cdef_uv [ i ] [ 1 ] = 0;
	}

	if ( header.coded_lossless || header.allow_intrabc || !decoder.sequence.cdef )
		return;

	header.cdef_damping = static_cast < int32_t > ( base::bits_take ( from, 2 ) ) + 3;
	header.cdef_bits = static_cast < int32_t > ( base::bits_take ( from, 2 ) );

	for ( int32_t i = 0; i < ( 1 << header.cdef_bits ); i++ ) {
		header.cdef_y [ i ] [ 0 ] = static_cast < int32_t > ( base::bits_take ( from, 4 ) );
		header.cdef_y [ i ] [ 1 ] = static_cast < int32_t > ( base::bits_take ( from, 2 ) );

		if ( header.cdef_y [ i ] [ 1 ] == 3 )
			header.cdef_y [ i ] [ 1 ]++;

		if ( !decoder.sequence.mono ) {
			header.cdef_uv [ i ] [ 0 ] = static_cast < int32_t > ( base::bits_take ( from, 4 ) );
			header.cdef_uv [ i ] [ 1 ] = static_cast < int32_t > ( base::bits_take ( from, 2 ) );

			if ( header.cdef_uv [ i ] [ 1 ] == 3 )
				header.cdef_uv [ i ] [ 1 ]++;
		}
	}
}

void media::av1_lr_params ( av1_decoder& decoder, base::bits_in& from ) {
	constexpr int32_t remap [ 4 ] = { 0, 3, 1, 2 };
	av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;

	header.uses_lr = false;

	for ( int32_t p = 0; p < 3; p++ )
		header.restore_type [ p ] = 0;

	if ( header.all_lossless || header.allow_intrabc || !sequence.restoration )
		return;

	bool chroma = false;
	int32_t planes = sequence.mono ? 1 : 3;

	for ( int32_t p = 0; p < planes; p++ ) {
		header.restore_type [ p ] = remap [ base::bits_take ( from, 2 ) ];

		if ( header.restore_type [ p ] != 0 ) {
			header.uses_lr = true;

			if ( p > 0 )
				chroma = true;
		}
	}

	if ( !header.uses_lr )
		return;

	int32_t shift = 0;

	if ( sequence.use_128 ) {
		shift = static_cast < int32_t > ( base::bits_take ( from, 1 ) ) + 1;
	} else {
		shift = static_cast < int32_t > ( base::bits_take ( from, 1 ) );

		if ( shift )
			shift += static_cast < int32_t > ( base::bits_take ( from, 1 ) );
	}

	header.restore_size [ 0 ] = 256 >> ( 2 - shift );

	int32_t uv_shift = sequence.sub_x && sequence.sub_y && chroma ? static_cast < int32_t > ( base::bits_take ( from, 1 ) ) : 0;

	header.restore_size [ 1 ] = header.restore_size [ 0 ] >> uv_shift;
	header.restore_size [ 2 ] = header.restore_size [ 0 ] >> uv_shift;
}

void media::av1_skip_mode_params ( av1_decoder& decoder, base::bits_in& from ) {
	av1_header& header = decoder.header;
	bool allowed = false;

	if ( !header.intra && header.reference_select && decoder.sequence.order_hint ) {
		int32_t forward = -1;
		int32_t backward = -1;
		int32_t forward_hint = 0;
		int32_t backward_hint = 0;

		for ( int32_t i = 0; i < 7; i++ ) {
			int32_t slot = decoder.ref_map [ header.ref_idx [ i ] ];
			int32_t hint = slot >= 0 ? decoder.pool [ slot ].order_hint : 0;

			if ( av1_relative_distance ( decoder, hint, header.order_hint ) < 0 ) {
				if ( forward < 0 || av1_relative_distance ( decoder, hint, forward_hint ) > 0 ) {
					forward = i;
					forward_hint = hint;
				}
			} else if ( av1_relative_distance ( decoder, hint, header.order_hint ) > 0 ) {
				if ( backward < 0 || av1_relative_distance ( decoder, hint, backward_hint ) < 0 ) {
					backward = i;
					backward_hint = hint;
				}
			}
		}

		if ( forward >= 0 && backward >= 0 ) {
			allowed = true;
			header.skip_frames [ 0 ] = 1 + base::least ( forward, backward );
			header.skip_frames [ 1 ] = 1 + base::most ( forward, backward );
		} else if ( forward >= 0 ) {
			int32_t second = -1;
			int32_t second_hint = 0;

			for ( int32_t i = 0; i < 7; i++ ) {
				int32_t slot = decoder.ref_map [ header.ref_idx [ i ] ];
				int32_t hint = slot >= 0 ? decoder.pool [ slot ].order_hint : 0;

				if ( av1_relative_distance ( decoder, hint, forward_hint ) < 0 ) {
					if ( second < 0 || av1_relative_distance ( decoder, hint, second_hint ) > 0 ) {
						second = i;
						second_hint = hint;
					}
				}
			}

			if ( second >= 0 ) {
				allowed = true;
				header.skip_frames [ 0 ] = 1 + base::least ( forward, second );
				header.skip_frames [ 1 ] = 1 + base::most ( forward, second );
			}
		}
	}

	header.skip_mode = allowed ? base::bits_take ( from, 1 ) != 0 : false;
}

int32_t media::av1_inverse_recenter ( int32_t r, int32_t v ) {
	if ( v > 2 * r )
		return v;

	if ( v & 1 )
		return r - ( ( v + 1 ) >> 1 );

	return r + ( v >> 1 );
}

int32_t media::av1_subexp ( base::bits_in& from, int32_t count ) {
	int32_t i = 0;
	int32_t mk = 0;
	int32_t k = 3;

	for ( int32_t guard = 0; guard < 32; guard++ ) {
		int32_t b2 = i ? k + i - 1 : k;
		int32_t a = 1 << b2;

		if ( count <= mk + 3 * a )
			return av1_ns ( from, count - mk ) + mk;

		if ( !base::bits_take ( from, 1 ) )
			return static_cast < int32_t > ( base::bits_take ( from, b2 ) ) + mk;

		i++;
		mk += a;
	}

	return mk;
}

int32_t media::av1_signed_subexp ( base::bits_in& from, int32_t low, int32_t high, int32_t reference ) {
	int32_t mx = high - low;
	int32_t r = reference - low;
	int32_t v = av1_subexp ( from, mx );
	int32_t x = ( r << 1 ) <= mx ? av1_inverse_recenter ( r, v ) : mx - 1 - av1_inverse_recenter ( mx - 1 - r, v );

	return x + low;
}

void media::av1_global_motion ( av1_decoder& decoder, base::bits_in& from ) {
	av1_header& header = decoder.header;

	for ( int32_t ref = 1; ref <= 7; ref++ ) {
		header.gm_type [ ref ] = av1_identity;

		for ( int32_t i = 0; i < 6; i++ )
			header.gm_params [ ref ] [ i ] = i % 3 == 2 ? 1 << av1_warp_bits : 0;
	}

	if ( header.intra )
		return;

	for ( int32_t ref = 1; ref <= 7; ref++ ) {
		int32_t type = av1_identity;

		if ( base::bits_take ( from, 1 ) ) {
			if ( base::bits_take ( from, 1 ) )
				type = av1_rotzoom;
			else
				type = base::bits_take ( from, 1 ) ? av1_translation : av1_affine;
		}

		header.gm_type [ ref ] = type;

		int32_t order [ 6 ] = { 2, 3, 4, 5, 0, 1 };

		for ( int32_t k = 0; k < 6; k++ ) {
			int32_t index = order [ k ];

			if ( index >= 2 && type < av1_rotzoom )
				continue;

			if ( index >= 4 && type != av1_affine ) {
				if ( index == 4 )
					header.gm_params [ ref ] [ 4 ] = -header.gm_params [ ref ] [ 3 ];
				else
					header.gm_params [ ref ] [ 5 ] = header.gm_params [ ref ] [ 2 ];

				continue;
			}

			if ( index < 2 && type < av1_translation )
				continue;

			int32_t abs_bits = 12;
			int32_t prec_bits = 15;

			if ( index < 2 ) {
				if ( type == av1_translation ) {
					abs_bits = 9 - ( header.high_precision_mv ? 0 : 1 );
					prec_bits = 3 - ( header.high_precision_mv ? 0 : 1 );
				} else {
					abs_bits = 12;
					prec_bits = 6;
				}
			}

			int32_t prec_diff = av1_warp_bits - prec_bits;
			int32_t round = index % 3 == 2 ? 1 << av1_warp_bits : 0;
			int32_t sub = index % 3 == 2 ? 1 << prec_bits : 0;
			int32_t mx = 1 << abs_bits;
			int32_t r = ( decoder.prev_gm [ ref ] [ index ] >> prec_diff ) - sub;

			header.gm_params [ ref ] [ index ] = ( av1_signed_subexp ( from, -mx, mx + 1, r ) << prec_diff ) + round;
		}
	}
}

void media::av1_film_grain_params ( av1_decoder& decoder, base::bits_in& from ) {
	av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;
	av1_film_grain& grain = header.grain;

	if ( !sequence.film_grain || ( !header.show && !header.showable ) ) {
		grain = av1_film_grain ( );

		return;
	}

	grain.apply = base::bits_take ( from, 1 ) != 0;

	if ( !grain.apply ) {
		grain = av1_film_grain ( );

		return;
	}

	grain.seed = static_cast < int32_t > ( base::bits_take ( from, 16 ) );
	grain.update = header.frame_type == av1_inter_frame ? base::bits_take ( from, 1 ) != 0 : true;

	if ( !grain.update ) {
		int32_t index = static_cast < int32_t > ( base::bits_take ( from, 3 ) );
		int32_t seed = grain.seed;
		int32_t slot = decoder.ref_map [ index ];

		if ( slot >= 0 )
			grain = decoder.pool [ slot ].grain;

		grain.seed = seed;
		grain.apply = true;
		grain.update = false;

		return;
	}

	grain.num_y = static_cast < int32_t > ( base::bits_take ( from, 4 ) );

	for ( int32_t i = 0; i < grain.num_y && i < 16; i++ ) {
		grain.y_value [ i ] = static_cast < int32_t > ( base::bits_take ( from, 8 ) );
		grain.y_scaling [ i ] = static_cast < int32_t > ( base::bits_take ( from, 8 ) );
	}

	grain.chroma_from_luma = sequence.mono ? false : base::bits_take ( from, 1 ) != 0;

	if ( sequence.mono || grain.chroma_from_luma || ( sequence.sub_x == 1 && sequence.sub_y == 1 && grain.num_y == 0 ) ) {
		grain.num_cb = 0;
		grain.num_cr = 0;
	} else {
		grain.num_cb = static_cast < int32_t > ( base::bits_take ( from, 4 ) );

		for ( int32_t i = 0; i < grain.num_cb && i < 16; i++ ) {
			grain.cb_value [ i ] = static_cast < int32_t > ( base::bits_take ( from, 8 ) );
			grain.cb_scaling [ i ] = static_cast < int32_t > ( base::bits_take ( from, 8 ) );
		}

		grain.num_cr = static_cast < int32_t > ( base::bits_take ( from, 4 ) );

		for ( int32_t i = 0; i < grain.num_cr && i < 16; i++ ) {
			grain.cr_value [ i ] = static_cast < int32_t > ( base::bits_take ( from, 8 ) );
			grain.cr_scaling [ i ] = static_cast < int32_t > ( base::bits_take ( from, 8 ) );
		}
	}

	grain.scaling_shift = static_cast < int32_t > ( base::bits_take ( from, 2 ) ) + 8;
	grain.ar_lag = static_cast < int32_t > ( base::bits_take ( from, 2 ) );

	int32_t luma_positions = 2 * grain.ar_lag * ( grain.ar_lag + 1 );
	int32_t chroma_positions = luma_positions;

	if ( grain.num_y ) {
		chroma_positions = luma_positions + 1;

		for ( int32_t i = 0; i < luma_positions; i++ )
			grain.ar_y [ i ] = static_cast < int32_t > ( base::bits_take ( from, 8 ) ) - 128;
	}

	if ( grain.chroma_from_luma || grain.num_cb )
		for ( int32_t i = 0; i < chroma_positions; i++ )
			grain.ar_cb [ i ] = static_cast < int32_t > ( base::bits_take ( from, 8 ) ) - 128;

	if ( grain.chroma_from_luma || grain.num_cr )
		for ( int32_t i = 0; i < chroma_positions; i++ )
			grain.ar_cr [ i ] = static_cast < int32_t > ( base::bits_take ( from, 8 ) ) - 128;

	grain.ar_shift = static_cast < int32_t > ( base::bits_take ( from, 2 ) ) + 6;
	grain.grain_scale_shift = static_cast < int32_t > ( base::bits_take ( from, 2 ) );

	if ( grain.num_cb ) {
		grain.cb_mult = static_cast < int32_t > ( base::bits_take ( from, 8 ) );
		grain.cb_luma_mult = static_cast < int32_t > ( base::bits_take ( from, 8 ) );
		grain.cb_offset = static_cast < int32_t > ( base::bits_take ( from, 9 ) );
	}

	if ( grain.num_cr ) {
		grain.cr_mult = static_cast < int32_t > ( base::bits_take ( from, 8 ) );
		grain.cr_luma_mult = static_cast < int32_t > ( base::bits_take ( from, 8 ) );
		grain.cr_offset = static_cast < int32_t > ( base::bits_take ( from, 9 ) );
	}

	grain.overlap = base::bits_take ( from, 1 ) != 0;
	grain.clip_restricted = base::bits_take ( from, 1 ) != 0;
}

void media::av1_set_frame_refs ( av1_decoder& decoder, int32_t last, int32_t gold ) {
	constexpr int32_t list [ 5 ] = { 2, 3, 5, 6, 7 };
	av1_header& header = decoder.header;
	bool used [ 8 ] = { };
	int32_t shifted [ 8 ] = { };
	int32_t current_hint = 1 << ( decoder.sequence.order_bits - 1 );

	for ( int32_t i = 0; i < 7; i++ )
		header.ref_idx [ i ] = -1;

	header.ref_idx [ 0 ] = last;
	header.ref_idx [ 3 ] = gold;
	used [ last ] = true;
	used [ gold ] = true;

	for ( int32_t i = 0; i < 8; i++ ) {
		int32_t slot = decoder.ref_map [ i ];
		int32_t hint = slot >= 0 ? decoder.pool [ slot ].order_hint : 0;

		shifted [ i ] = current_hint + av1_relative_distance ( decoder, hint, header.order_hint );
	}

	int32_t earliest_hint = shifted [ gold ];
	int32_t ref = -1;
	int32_t best = 0;

	for ( int32_t i = 0; i < 8; i++ ) {
		if ( !used [ i ] && shifted [ i ] >= current_hint && ( ref < 0 || shifted [ i ] >= best ) ) {
			ref = i;
			best = shifted [ i ];
		}
	}

	if ( ref >= 0 ) {
		header.ref_idx [ 6 ] = ref;
		used [ ref ] = true;
	}

	for ( int32_t pick = 0; pick < 2; pick++ ) {
		ref = -1;

		for ( int32_t i = 0; i < 8; i++ ) {
			if ( !used [ i ] && shifted [ i ] >= current_hint && ( ref < 0 || shifted [ i ] < best ) ) {
				ref = i;
				best = shifted [ i ];
			}
		}

		if ( ref >= 0 ) {
			header.ref_idx [ pick == 0 ? 4 : 5 ] = ref;
			used [ ref ] = true;
		}
	}

	for ( int32_t k = 0; k < 5; k++ ) {
		int32_t frame = list [ k ];

		if ( header.ref_idx [ frame - 1 ] >= 0 )
			continue;

		ref = -1;

		for ( int32_t i = 0; i < 8; i++ ) {
			if ( !used [ i ] && shifted [ i ] < current_hint && ( ref < 0 || shifted [ i ] >= best ) ) {
				ref = i;
				best = shifted [ i ];
			}
		}

		if ( ref >= 0 ) {
			header.ref_idx [ frame - 1 ] = ref;
			used [ ref ] = true;
		}
	}

	ref = -1;

	for ( int32_t i = 0; i < 8; i++ ) {
		if ( ref < 0 || shifted [ i ] < earliest_hint ) {
			ref = i;
			earliest_hint = shifted [ i ];
		}
	}

	for ( int32_t i = 0; i < 7; i++ )
		if ( header.ref_idx [ i ] < 0 )
			header.ref_idx [ i ] = ref;
}

void media::av1_past_independence ( av1_decoder& decoder ) {
	av1_header& header = decoder.header;

	for ( int32_t i = 0; i < 8; i++ ) {
		for ( int32_t j = 0; j < 8; j++ ) {
			header.segments.enabled_features [ i ] [ j ] = false;
			header.segments.data [ i ] [ j ] = 0;
		}
	}

	for ( int32_t ref = 1; ref <= 7; ref++ )
		for ( int32_t i = 0; i < 6; i++ )
			decoder.prev_gm [ ref ] [ i ] = i % 3 == 2 ? 1 << av1_warp_bits : 0;

	header.loop = av1_loop_params ( );
	header.loop.delta_enabled = true;
}

void media::av1_load_previous ( av1_decoder& decoder ) {
	av1_header& header = decoder.header;
	int32_t slot = decoder.ref_map [ header.ref_idx [ header.primary_ref ] ];

	if ( slot < 0 ) {
		av1_past_independence ( decoder );

		return;
	}

	const av1_frame& previous = decoder.pool [ slot ];

	for ( int32_t ref = 0; ref < 8; ref++ )
		for ( int32_t i = 0; i < 6; i++ )
			decoder.prev_gm [ ref ] [ i ] = previous.gm_params [ ref ] [ i ];

	for ( int32_t i = 0; i < 8; i++ )
		header.loop.ref_deltas [ i ] = previous.loop.ref_deltas [ i ];

	header.loop.mode_deltas [ 0 ] = previous.loop.mode_deltas [ 0 ];
	header.loop.mode_deltas [ 1 ] = previous.loop.mode_deltas [ 1 ];
	header.segments = previous.segments;
}

bool media::av1_frame_header ( av1_decoder& decoder, base::bits_in& from ) {
	const av1_sequence& sequence = decoder.sequence;
	av1_header& header = decoder.header;
	int32_t all = 255;

	header = av1_header ( );

	if ( sequence.reduced ) {
		header.frame_type = av1_key_frame;
		header.intra = true;
		header.show = true;
	} else {
		header.show_existing = base::bits_take ( from, 1 ) != 0;

		if ( header.show_existing ) {
			header.existing_slot = static_cast < int32_t > ( base::bits_take ( from, 3 ) );

			if ( sequence.decoder_model && !sequence.equal_interval )
				base::bits_skip ( from, sequence.presentation_length );

			if ( sequence.frame_ids )
				base::bits_skip ( from, sequence.id_length );

			int32_t slot = decoder.ref_map [ header.existing_slot ];

			if ( slot < 0 )
				return false;

			header.frame_type = decoder.pool [ slot ].frame_type;
			header.refresh = header.frame_type == av1_key_frame ? all : 0;

			if ( sequence.film_grain )
				header.grain = decoder.pool [ slot ].grain;

			return !from.failed;
		}

		header.frame_type = static_cast < int32_t > ( base::bits_take ( from, 2 ) );
		header.intra = header.frame_type == av1_intra_only || header.frame_type == av1_key_frame;
		header.show = base::bits_take ( from, 1 ) != 0;

		if ( header.show && sequence.decoder_model && !sequence.equal_interval )
			base::bits_skip ( from, sequence.presentation_length );

		header.showable = header.show ? header.frame_type != av1_key_frame : base::bits_take ( from, 1 ) != 0;

		if ( header.frame_type == av1_switch_frame || ( header.frame_type == av1_key_frame && header.show ) )
			header.error_resilient = true;
		else
			header.error_resilient = base::bits_take ( from, 1 ) != 0;
	}

	if ( header.frame_type == av1_key_frame && header.show ) {
		for ( int32_t i = 0; i < 8; i++ ) {
			decoder.ref_valid [ i ] = false;

			if ( decoder.ref_map [ i ] >= 0 )
				decoder.pool [ decoder.ref_map [ i ] ].order_hint = 0;
		}
	}

	header.disable_cdf_update = base::bits_take ( from, 1 ) != 0;
	header.screen_tools = sequence.screen_tools == 2 ? base::bits_take ( from, 1 ) != 0 : sequence.screen_tools != 0;

	if ( header.screen_tools )
		header.integer_mv = sequence.integer_mv == 2 ? base::bits_take ( from, 1 ) != 0 : sequence.integer_mv != 0;
	else
		header.integer_mv = false;

	if ( header.intra )
		header.integer_mv = true;

	if ( sequence.frame_ids )
		header.frame_id = static_cast < int32_t > ( base::bits_take ( from, sequence.id_length ) );

	if ( header.frame_type == av1_switch_frame )
		header.size_override = true;
	else if ( sequence.reduced )
		header.size_override = false;
	else
		header.size_override = base::bits_take ( from, 1 ) != 0;

	header.order_hint = static_cast < int32_t > ( base::bits_take ( from, sequence.order_bits ) );
	header.primary_ref = header.intra || header.error_resilient ? 7 : static_cast < int32_t > ( base::bits_take ( from, 3 ) );

	if ( sequence.decoder_model && base::bits_take ( from, 1 ) ) {
		for ( int32_t op = 0; op < sequence.op_count; op++ ) {
			if ( !sequence.op_model [ op ] )
				continue;

			int32_t idc = sequence.op_idc [ op ];
			bool temporal = ( idc >> decoder.temporal_id ) & 1;
			bool spatial = ( idc >> ( decoder.spatial_id + 8 ) ) & 1;

			if ( idc == 0 || ( temporal && spatial ) )
				base::bits_skip ( from, sequence.removal_length );
		}
	}

	if ( header.frame_type == av1_switch_frame || ( header.frame_type == av1_key_frame && header.show ) )
		header.refresh = all;
	else
		header.refresh = static_cast < int32_t > ( base::bits_take ( from, 8 ) );

	if ( ( !header.intra || header.refresh != all ) && header.error_resilient && sequence.order_hint ) {
		for ( int32_t i = 0; i < 8; i++ ) {
			int32_t hint = static_cast < int32_t > ( base::bits_take ( from, sequence.order_bits ) );
			int32_t slot = decoder.ref_map [ i ];

			if ( slot < 0 || decoder.pool [ slot ].order_hint != hint || !decoder.ref_valid [ i ] ) {
				decoder.ref_valid [ i ] = false;

				if ( slot >= 0 )
					decoder.pool [ slot ].order_hint = hint;
			}
		}
	}

	if ( header.intra ) {
		av1_frame_size ( decoder, from );
		av1_render_size ( decoder, from );

		if ( header.screen_tools && header.upscaled_width == header.width )
			header.allow_intrabc = base::bits_take ( from, 1 ) != 0;
	} else {
		bool short_signaling = sequence.order_hint ? base::bits_take ( from, 1 ) != 0 : false;

		if ( short_signaling ) {
			int32_t last = static_cast < int32_t > ( base::bits_take ( from, 3 ) );
			int32_t gold = static_cast < int32_t > ( base::bits_take ( from, 3 ) );

			av1_set_frame_refs ( decoder, last, gold );
		}

		for ( int32_t i = 0; i < 7; i++ ) {
			if ( !short_signaling )
				header.ref_idx [ i ] = static_cast < int32_t > ( base::bits_take ( from, 3 ) );

			if ( sequence.frame_ids )
				base::bits_skip ( from, sequence.delta_id_length );

			if ( decoder.ref_map [ header.ref_idx [ i ] ] < 0 )
				return false;
		}

		if ( header.size_override && !header.error_resilient ) {
			av1_size_with_refs ( decoder, from );
		} else {
			av1_frame_size ( decoder, from );
			av1_render_size ( decoder, from );
		}

		header.high_precision_mv = header.integer_mv ? false : base::bits_take ( from, 1 ) != 0;
		header.interp = base::bits_take ( from, 1 ) ? 4 : static_cast < int32_t > ( base::bits_take ( from, 2 ) );
		header.motion_switchable = base::bits_take ( from, 1 ) != 0;
		header.use_ref_mvs = header.error_resilient || !sequence.ref_frame_mvs ? false : base::bits_take ( from, 1 ) != 0;

		for ( int32_t i = 0; i < 7; i++ ) {
			int32_t hint = decoder.pool [ decoder.ref_map [ header.ref_idx [ i ] ] ].order_hint;

			header.order_hints [ i + 1 ] = hint;
			header.sign_bias [ i + 1 ] = sequence.order_hint && av1_relative_distance ( decoder, hint, header.order_hint ) > 0 ? 1 : 0;
		}
	}

	if ( decoder.corrupt || header.width <= 0 || header.height <= 0 )
		return false;

	header.disable_frame_end_update = sequence.reduced || header.disable_cdf_update ? true : base::bits_take ( from, 1 ) != 0;

	if ( header.primary_ref == 7 ) {
		av1_init_mode_cdfs ( decoder.frame_cdfs );
		av1_past_independence ( decoder );
	} else {
		int32_t slot = decoder.ref_map [ header.ref_idx [ header.primary_ref ] ];

		if ( slot < 0 )
			return false;

		decoder.frame_cdfs = decoder.pool [ slot ].cdfs;
		av1_load_previous ( decoder );
	}

	if ( !av1_tile_info ( decoder, from ) )
		return false;

	av1_quantization ( decoder, from );
	av1_segmentation_params ( decoder, from );

	header.delta_q_present = header.base_q > 0 ? base::bits_take ( from, 1 ) != 0 : false;

	if ( header.delta_q_present )
		header.delta_q_res = static_cast < int32_t > ( base::bits_take ( from, 2 ) );

	if ( header.delta_q_present ) {
		header.delta_lf_present = header.allow_intrabc ? false : base::bits_take ( from, 1 ) != 0;

		if ( header.delta_lf_present ) {
			header.delta_lf_res = static_cast < int32_t > ( base::bits_take ( from, 2 ) );
			header.delta_lf_multi = base::bits_take ( from, 1 ) != 0;
		}
	}

	if ( header.primary_ref == 7 )
		av1_init_coef_cdfs ( decoder.frame_cdfs, header.base_q );

	header.coded_lossless = true;

	for ( int32_t segment = 0; segment < 8; segment++ ) {
		int32_t q = av1_qindex ( decoder, true, segment, 0 );
		bool lossless = q == 0 && header.delta_q [ 0 ] [ 0 ] == 0 && header.delta_q [ 1 ] [ 0 ] == 0 && header.delta_q [ 1 ] [ 1 ] == 0 && header.delta_q [ 2 ] [ 0 ] == 0 && header.delta_q [ 2 ] [ 1 ] == 0;

		header.lossless [ segment ] = lossless;

		if ( !lossless )
			header.coded_lossless = false;

		for ( int32_t p = 0; p < 3; p++ )
			header.seg_qm [ p ] [ segment ] = header.qmatrix && !lossless ? header.qm [ p ] : 15;
	}

	header.all_lossless = header.coded_lossless && header.width == header.upscaled_width;
	av1_loop_filter_params ( decoder, from );
	av1_cdef_params ( decoder, from );
	av1_lr_params ( decoder, from );
	header.tx_mode = header.coded_lossless ? 0 : base::bits_take ( from, 1 ) ? 2 : 1;
	header.reference_select = header.intra ? false : base::bits_take ( from, 1 ) != 0;
	av1_skip_mode_params ( decoder, from );
	header.allow_warped = header.intra || header.error_resilient || !sequence.warped_motion ? false : base::bits_take ( from, 1 ) != 0;
	header.reduced_tx = base::bits_take ( from, 1 ) != 0;
	av1_global_motion ( decoder, from );
	av1_film_grain_params ( decoder, from );

	return !from.failed;
}