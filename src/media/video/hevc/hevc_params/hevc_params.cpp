#include "media/video/hevc/hevc_params/hevc_params.h"
#include "media/video/hevc/hevc_tables/hevc_tables.h"
#include "media/video/avc/avc_reader/avc_reader.h"
#include "base/math/math.h"

int32_t media::hevc_ceil_log2 ( int32_t value ) {
	int32_t bits = 0;

	while ( ( 1 << bits ) < value )
		bits++;

	return bits;
}

int32_t media::hevc_profile ( base::bits_in& from, int32_t sub_layers ) {
	bool profile_present [ 8 ] = { };
	bool level_present [ 8 ] = { };

	base::bits_skip ( from, 3 );

	int32_t profile = static_cast < int32_t > ( base::bits_take ( from, 5 ) );

	base::bits_skip ( from, 24 );
	base::bits_skip ( from, 32 );
	base::bits_skip ( from, 32 );

	for ( int32_t i = 0; i < sub_layers - 1; i++ ) {
		profile_present [ i ] = base::bits_take ( from, 1 ) != 0;
		level_present [ i ] = base::bits_take ( from, 1 ) != 0;
	}

	if ( sub_layers > 1 )
		for ( int32_t i = sub_layers - 1; i < 8; i++ )
			base::bits_skip ( from, 2 );

	for ( int32_t i = 0; i < sub_layers - 1; i++ ) {
		if ( profile_present [ i ] ) {
			base::bits_skip ( from, 32 );
			base::bits_skip ( from, 32 );
			base::bits_skip ( from, 24 );
		}

		if ( level_present [ i ] )
			base::bits_skip ( from, 8 );
	}

	return profile;
}

void media::hevc_default_scaling ( hevc_scaling& into ) {
	for ( int32_t size = 0; size < 4; size++ ) {
		for ( int32_t matrix = 0; matrix < 6; matrix++ ) {
			for ( int32_t i = 0; i < 64; i++ )
				into.lists [ size ] [ matrix ] [ i ] = size == 0 ? 16 : matrix < 3 ? hevc_default_intra [ i ] : hevc_default_inter [ i ];

			into.dc [ size ] [ matrix ] = 16;
		}
	}
}

bool media::hevc_scaling_data ( base::bits_in& from, hevc_scaling& into ) {
	hevc_default_scaling ( into );

	for ( int32_t size = 0; size < 4; size++ ) {
		for ( int32_t matrix = 0; matrix < 6; matrix += size == 3 ? 3 : 1 ) {
			bool explicit_list = base::bits_take ( from, 1 ) != 0;
			int32_t count = size == 0 ? 16 : 64;

			if ( !explicit_list ) {
				int32_t delta = static_cast < int32_t > ( avc_ue ( from ) );

				if ( delta != 0 ) {
					int32_t reference = matrix - delta * ( size == 3 ? 3 : 1 );

					if ( reference < 0 )
						return false;

					base::copy ( into.lists [ size ] [ matrix ], into.lists [ size ] [ reference ], 64 );
					into.dc [ size ] [ matrix ] = into.dc [ size ] [ reference ];
				}

				continue;
			}

			int32_t next = 8;

			if ( size > 1 ) {
				next = avc_se ( from ) + 8;
				into.dc [ size ] [ matrix ] = static_cast < uint8_t > ( next );
			}

			for ( int32_t i = 0; i < count; i++ ) {
				next = ( next + avc_se ( from ) + 256 ) % 256;

				int32_t log2 = size == 0 ? 2 : 3;
				int32_t x = hevc_scans [ log2 ] [ 0 ] [ i ] [ 0 ];
				int32_t y = hevc_scans [ log2 ] [ 0 ] [ i ] [ 1 ];

				into.lists [ size ] [ matrix ] [ y * ( 1 << log2 ) + x ] = static_cast < uint8_t > ( next );
			}
		}
	}

	for ( int32_t matrix = 1; matrix < 6; matrix++ ) {
		if ( matrix == 3 )
			continue;

		base::copy ( into.lists [ 3 ] [ matrix ], into.lists [ 2 ] [ matrix ], 64 );
		into.dc [ 3 ] [ matrix ] = into.dc [ 2 ] [ matrix ];
	}

	return !from.failed;
}

bool media::hevc_short_rps ( base::bits_in& from, const hevc_rps* sets, int32_t index, int32_t count, hevc_rps& into ) {
	bool predicted = index != 0 && base::bits_take ( from, 1 ) != 0;

	into = hevc_rps ( );

	if ( predicted ) {
		int32_t delta_index = 1;

		if ( index == count )
			delta_index = static_cast < int32_t > ( avc_ue ( from ) ) + 1;

		int32_t sign = static_cast < int32_t > ( base::bits_take ( from, 1 ) );
		int32_t magnitude = static_cast < int32_t > ( avc_ue ( from ) ) + 1;
		int32_t delta_rps = sign ? -magnitude : magnitude;
		int32_t reference_index = index - delta_index;

		if ( reference_index < 0 || reference_index >= index )
			return false;

		const hevc_rps& reference = sets [ reference_index ];
		int32_t total = reference.negatives + reference.positives;
		bool used [ 33 ] = { };
		bool use_delta [ 33 ] = { };

		for ( int32_t j = 0; j <= total; j++ ) {
			used [ j ] = base::bits_take ( from, 1 ) != 0;
			use_delta [ j ] = used [ j ] ? true : base::bits_take ( from, 1 ) != 0;
		}

		int32_t s0 [ 32 ] = { };
		bool u0 [ 32 ] = { };
		int32_t s1 [ 32 ] = { };
		bool u1 [ 32 ] = { };
		int32_t n0 = 0;
		int32_t n1 = 0;

		for ( int32_t j = reference.positives - 1; j >= 0; j-- ) {
			int32_t poc = reference.deltas [ reference.negatives + j ] + delta_rps;

			if ( poc < 0 && use_delta [ reference.negatives + j ] && n0 < 16 ) {
				s0 [ n0 ] = poc;
				u0 [ n0++ ] = used [ reference.negatives + j ];
			}
		}

		if ( delta_rps < 0 && use_delta [ total ] && n0 < 16 ) {
			s0 [ n0 ] = delta_rps;
			u0 [ n0++ ] = used [ total ];
		}

		for ( int32_t j = 0; j < reference.negatives; j++ ) {
			int32_t poc = reference.deltas [ j ] + delta_rps;

			if ( poc < 0 && use_delta [ j ] && n0 < 16 ) {
				s0 [ n0 ] = poc;
				u0 [ n0++ ] = used [ j ];
			}
		}

		for ( int32_t j = reference.negatives - 1; j >= 0; j-- ) {
			int32_t poc = reference.deltas [ j ] + delta_rps;

			if ( poc > 0 && use_delta [ j ] && n1 < 16 ) {
				s1 [ n1 ] = poc;
				u1 [ n1++ ] = used [ j ];
			}
		}

		if ( delta_rps > 0 && use_delta [ total ] && n1 < 16 ) {
			s1 [ n1 ] = delta_rps;
			u1 [ n1++ ] = used [ total ];
		}

		for ( int32_t j = 0; j < reference.positives; j++ ) {
			int32_t poc = reference.deltas [ reference.negatives + j ] + delta_rps;

			if ( poc > 0 && use_delta [ reference.negatives + j ] && n1 < 16 ) {
				s1 [ n1 ] = poc;
				u1 [ n1++ ] = used [ reference.negatives + j ];
			}
		}

		into.negatives = n0;
		into.positives = n1;

		for ( int32_t i = 0; i < n0; i++ ) {
			into.deltas [ i ] = s0 [ i ];
			into.used [ i ] = u0 [ i ];
		}

		for ( int32_t i = 0; i < n1; i++ ) {
			into.deltas [ n0 + i ] = s1 [ i ];
			into.used [ n0 + i ] = u1 [ i ];
		}

		return !from.failed;
	}

	int32_t negatives = static_cast < int32_t > ( avc_ue ( from ) );
	int32_t positives = static_cast < int32_t > ( avc_ue ( from ) );

	if ( negatives > 16 || positives > 16 || negatives + positives > 16 )
		return false;

	into.negatives = negatives;
	into.positives = positives;

	int32_t poc = 0;

	for ( int32_t i = 0; i < negatives; i++ ) {
		poc -= static_cast < int32_t > ( avc_ue ( from ) ) + 1;
		into.deltas [ i ] = poc;
		into.used [ i ] = base::bits_take ( from, 1 ) != 0;
	}

	poc = 0;

	for ( int32_t i = 0; i < positives; i++ ) {
		poc += static_cast < int32_t > ( avc_ue ( from ) ) + 1;
		into.deltas [ negatives + i ] = poc;
		into.used [ negatives + i ] = base::bits_take ( from, 1 ) != 0;
	}

	return !from.failed;
}

void media::hevc_sub_layer_hrd ( base::bits_in& from, int32_t count, bool sub_pic ) {
	for ( int32_t i = 0; i < count; i++ ) {
		avc_ue ( from );
		avc_ue ( from );

		if ( sub_pic ) {
			avc_ue ( from );
			avc_ue ( from );
		}

		base::bits_skip ( from, 1 );
	}
}

void media::hevc_hrd ( base::bits_in& from, bool common, int32_t sub_layers ) {
	bool nal = false;
	bool vcl = false;
	bool sub_pic = false;

	if ( common ) {
		nal = base::bits_take ( from, 1 ) != 0;
		vcl = base::bits_take ( from, 1 ) != 0;

		if ( nal || vcl ) {
			sub_pic = base::bits_take ( from, 1 ) != 0;

			if ( sub_pic )
				base::bits_skip ( from, 19 );

			base::bits_skip ( from, 8 );

			if ( sub_pic )
				base::bits_skip ( from, 4 );

			base::bits_skip ( from, 15 );
		}
	}

	for ( int32_t i = 0; i < sub_layers; i++ ) {
		bool fixed_general = base::bits_take ( from, 1 ) != 0;
		bool fixed_within = true;
		bool low_delay = false;
		int32_t cpb_count = 1;

		if ( !fixed_general )
			fixed_within = base::bits_take ( from, 1 ) != 0;

		if ( fixed_within )
			avc_ue ( from );
		else
			low_delay = base::bits_take ( from, 1 ) != 0;

		if ( !low_delay )
			cpb_count = static_cast < int32_t > ( avc_ue ( from ) ) + 1;

		if ( cpb_count > 32 ) {
			from.failed = true;

			return;
		}

		if ( nal )
			hevc_sub_layer_hrd ( from, cpb_count, sub_pic );

		if ( vcl )
			hevc_sub_layer_hrd ( from, cpb_count, sub_pic );
	}
}

void media::hevc_vui ( base::bits_in& from, hevc_sps& into ) {
	if ( base::bits_take ( from, 1 ) ) {
		if ( base::bits_take ( from, 8 ) == 255 )
			base::bits_skip ( from, 32 );
	}

	if ( base::bits_take ( from, 1 ) )
		base::bits_skip ( from, 1 );

	if ( base::bits_take ( from, 1 ) ) {
		base::bits_skip ( from, 3 );
		into.full_range = base::bits_take ( from, 1 ) != 0;

		if ( base::bits_take ( from, 1 ) ) {
			base::bits_skip ( from, 16 );
			into.matrix = static_cast < int32_t > ( base::bits_take ( from, 8 ) );
		}
	}

	if ( base::bits_take ( from, 1 ) ) {
		avc_ue ( from );
		avc_ue ( from );
	}

	base::bits_skip ( from, 3 );

	if ( base::bits_take ( from, 1 ) ) {
		avc_ue ( from );
		avc_ue ( from );
		avc_ue ( from );
		avc_ue ( from );
	}

	if ( base::bits_take ( from, 1 ) ) {
		base::bits_skip ( from, 32 );
		base::bits_skip ( from, 32 );

		if ( base::bits_take ( from, 1 ) )
			avc_ue ( from );

		if ( base::bits_take ( from, 1 ) )
			hevc_hrd ( from, true, into.max_sub_layers );
	}

	if ( base::bits_take ( from, 1 ) ) {
		base::bits_skip ( from, 3 );
		avc_ue ( from );
		avc_ue ( from );
		avc_ue ( from );
		avc_ue ( from );
		avc_ue ( from );
	}
}

bool media::hevc_parse_sps ( hevc_decoder& decoder, base::bits_in& from ) {
	base::bits_skip ( from, 4 );

	int32_t sub_layers = static_cast < int32_t > ( base::bits_take ( from, 3 ) ) + 1;

	base::bits_skip ( from, 1 );

	int32_t profile = hevc_profile ( from, sub_layers );
	uint32_t id = avc_ue ( from );

	if ( id >= 16 || from.failed )
		return false;

	hevc_sps& sps = decoder.sequences [ id ];

	sps = hevc_sps ( );
	sps.profile = profile;
	sps.max_sub_layers = sub_layers;
	sps.chroma_format = static_cast < int32_t > ( avc_ue ( from ) );

	if ( sps.chroma_format > 3 )
		return false;

	if ( sps.chroma_format == 3 )
		sps.separate_planes = base::bits_take ( from, 1 ) != 0;

	sps.chroma_array = sps.separate_planes ? 0 : sps.chroma_format;
	sps.sub_x = sps.chroma_format == 1 || sps.chroma_format == 2 ? 1 : 0;
	sps.sub_y = sps.chroma_format == 1 ? 1 : 0;
	sps.width = static_cast < int32_t > ( avc_ue ( from ) );
	sps.height = static_cast < int32_t > ( avc_ue ( from ) );

	if ( sps.width <= 0 || sps.height <= 0 || static_cast < int64_t > ( sps.width ) * sps.height > ( 1 << 26 ) )
		return false;

	if ( base::bits_take ( from, 1 ) ) {
		int32_t unit_x = sps.chroma_array == 1 || sps.chroma_array == 2 ? 2 : 1;
		int32_t unit_y = sps.chroma_array == 1 ? 2 : 1;

		sps.crop_left = static_cast < int32_t > ( avc_ue ( from ) ) * unit_x;
		sps.crop_right = static_cast < int32_t > ( avc_ue ( from ) ) * unit_x;
		sps.crop_top = static_cast < int32_t > ( avc_ue ( from ) ) * unit_y;
		sps.crop_bottom = static_cast < int32_t > ( avc_ue ( from ) ) * unit_y;

		if ( sps.crop_left + sps.crop_right >= sps.width || sps.crop_top + sps.crop_bottom >= sps.height )
			return false;
	}

	sps.depth = static_cast < int32_t > ( avc_ue ( from ) ) + 8;
	sps.chroma_depth = static_cast < int32_t > ( avc_ue ( from ) ) + 8;

	if ( sps.depth > 16 || sps.chroma_depth > 16 )
		return false;

	sps.poc_bits = static_cast < int32_t > ( avc_ue ( from ) ) + 4;

	if ( sps.poc_bits > 16 )
		return false;

	bool ordering = base::bits_take ( from, 1 ) != 0;

	for ( int32_t i = ordering ? 0 : sub_layers - 1; i < sub_layers; i++ ) {
		sps.max_dec [ i ] = static_cast < int32_t > ( avc_ue ( from ) ) + 1;
		sps.reorder [ i ] = static_cast < int32_t > ( avc_ue ( from ) );
		sps.latency [ i ] = static_cast < int32_t > ( avc_ue ( from ) );
	}

	if ( !ordering ) {
		for ( int32_t i = 0; i < sub_layers - 1; i++ ) {
			sps.max_dec [ i ] = sps.max_dec [ sub_layers - 1 ];
			sps.reorder [ i ] = sps.reorder [ sub_layers - 1 ];
			sps.latency [ i ] = sps.latency [ sub_layers - 1 ];
		}
	}

	sps.log2_min_cb = static_cast < int32_t > ( avc_ue ( from ) ) + 3;
	sps.log2_ctb = sps.log2_min_cb + static_cast < int32_t > ( avc_ue ( from ) );
	sps.log2_min_tb = static_cast < int32_t > ( avc_ue ( from ) ) + 2;
	sps.log2_max_tb = sps.log2_min_tb + static_cast < int32_t > ( avc_ue ( from ) );

	if ( sps.log2_ctb > 6 || sps.log2_ctb < 4 || sps.log2_max_tb > 5 || sps.log2_min_tb >= sps.log2_min_cb || sps.log2_max_tb > sps.log2_ctb )
		return false;

	sps.depth_inter = static_cast < int32_t > ( avc_ue ( from ) );
	sps.depth_intra = static_cast < int32_t > ( avc_ue ( from ) );
	sps.scaling_enabled = base::bits_take ( from, 1 ) != 0;
	hevc_default_scaling ( sps.scaling );

	if ( sps.scaling_enabled && base::bits_take ( from, 1 ) )
		if ( !hevc_scaling_data ( from, sps.scaling ) )
			return false;

	sps.amp = base::bits_take ( from, 1 ) != 0;
	sps.sao = base::bits_take ( from, 1 ) != 0;
	sps.pcm = base::bits_take ( from, 1 ) != 0;

	if ( sps.pcm ) {
		sps.pcm_depth = static_cast < int32_t > ( base::bits_take ( from, 4 ) ) + 1;
		sps.pcm_chroma_depth = static_cast < int32_t > ( base::bits_take ( from, 4 ) ) + 1;
		sps.log2_min_pcm = static_cast < int32_t > ( avc_ue ( from ) ) + 3;
		sps.log2_max_pcm = sps.log2_min_pcm + static_cast < int32_t > ( avc_ue ( from ) );
		sps.pcm_loop_off = base::bits_take ( from, 1 ) != 0;
	}

	sps.rps_count = static_cast < int32_t > ( avc_ue ( from ) );

	if ( sps.rps_count > 64 )
		return false;

	for ( int32_t i = 0; i < sps.rps_count; i++ )
		if ( !hevc_short_rps ( from, sps.rps, i, sps.rps_count, sps.rps [ i ] ) )
			return false;

	sps.long_term = base::bits_take ( from, 1 ) != 0;

	if ( sps.long_term ) {
		sps.lt_count = static_cast < int32_t > ( avc_ue ( from ) );

		if ( sps.lt_count > 32 )
			return false;

		for ( int32_t i = 0; i < sps.lt_count; i++ ) {
			sps.lt_poc [ i ] = static_cast < int32_t > ( base::bits_take ( from, sps.poc_bits ) );
			sps.lt_used [ i ] = base::bits_take ( from, 1 ) != 0;
		}
	}

	sps.temporal_mvp = base::bits_take ( from, 1 ) != 0;
	sps.strong_smoothing = base::bits_take ( from, 1 ) != 0;

	if ( base::bits_take ( from, 1 ) )
		hevc_vui ( from, sps );

	if ( base::bits_take ( from, 1 ) ) {
		bool range = base::bits_take ( from, 1 ) != 0;

		base::bits_skip ( from, 7 );

		if ( range ) {
			sps.skip_rotation = base::bits_take ( from, 1 ) != 0;
			sps.skip_context = base::bits_take ( from, 1 ) != 0;
			sps.implicit_rdpcm = base::bits_take ( from, 1 ) != 0;
			sps.explicit_rdpcm = base::bits_take ( from, 1 ) != 0;
			sps.extended_precision = base::bits_take ( from, 1 ) != 0;
			sps.smoothing_off = base::bits_take ( from, 1 ) != 0;
			sps.high_offsets = base::bits_take ( from, 1 ) != 0;
			sps.persistent_rice = base::bits_take ( from, 1 ) != 0;
			sps.bypass_align = base::bits_take ( from, 1 ) != 0;
		}
	}

	int32_t ctb = 1 << sps.log2_ctb;

	sps.ctb_cols = ( sps.width + ctb - 1 ) >> sps.log2_ctb;
	sps.ctb_rows = ( sps.height + ctb - 1 ) >> sps.log2_ctb;
	sps.min_cb_cols = sps.width >> sps.log2_min_cb;
	sps.min_cb_rows = sps.height >> sps.log2_min_cb;

	if ( ( sps.width & ( ( 1 << sps.log2_min_cb ) - 1 ) ) != 0 || ( sps.height & ( ( 1 << sps.log2_min_cb ) - 1 ) ) != 0 )
		return false;

	sps.valid = !from.failed;

	return sps.valid;
}

bool media::hevc_parse_pps ( hevc_decoder& decoder, base::bits_in& from ) {
	uint32_t id = avc_ue ( from );

	if ( id >= 64 || from.failed )
		return false;

	hevc_pps& pps = decoder.sets [ id ];

	pps = hevc_pps ( );
	pps.sps_id = static_cast < int32_t > ( avc_ue ( from ) );

	if ( pps.sps_id >= 16 )
		return false;

	pps.dependent_slices = base::bits_take ( from, 1 ) != 0;
	pps.output_flag_present = base::bits_take ( from, 1 ) != 0;
	pps.extra_bits = static_cast < int32_t > ( base::bits_take ( from, 3 ) );
	pps.sign_hiding = base::bits_take ( from, 1 ) != 0;
	pps.cabac_init_present = base::bits_take ( from, 1 ) != 0;
	pps.ref_default [ 0 ] = static_cast < int32_t > ( avc_ue ( from ) ) + 1;
	pps.ref_default [ 1 ] = static_cast < int32_t > ( avc_ue ( from ) ) + 1;

	if ( pps.ref_default [ 0 ] > 15 || pps.ref_default [ 1 ] > 15 )
		return false;

	pps.init_qp = 26 + avc_se ( from );
	pps.constrained_intra = base::bits_take ( from, 1 ) != 0;
	pps.transform_skip = base::bits_take ( from, 1 ) != 0;
	pps.qp_delta_enabled = base::bits_take ( from, 1 ) != 0;

	if ( pps.qp_delta_enabled )
		pps.qp_delta_depth = static_cast < int32_t > ( avc_ue ( from ) );

	pps.cb_offset = avc_se ( from );
	pps.cr_offset = avc_se ( from );
	pps.slice_chroma_offsets = base::bits_take ( from, 1 ) != 0;
	pps.weighted = base::bits_take ( from, 1 ) != 0;
	pps.weighted_bi = base::bits_take ( from, 1 ) != 0;
	pps.transquant_bypass = base::bits_take ( from, 1 ) != 0;
	pps.tiles = base::bits_take ( from, 1 ) != 0;
	pps.wpp = base::bits_take ( from, 1 ) != 0;

	if ( pps.tiles ) {
		pps.tile_cols = static_cast < int32_t > ( avc_ue ( from ) ) + 1;
		pps.tile_rows = static_cast < int32_t > ( avc_ue ( from ) ) + 1;

		if ( pps.tile_cols > 64 || pps.tile_rows > 64 )
			return false;

		pps.uniform = base::bits_take ( from, 1 ) != 0;

		if ( !pps.uniform ) {
			for ( int32_t i = 0; i < pps.tile_cols - 1; i++ )
				pps.col_widths [ i ] = static_cast < int32_t > ( avc_ue ( from ) ) + 1;

			for ( int32_t i = 0; i < pps.tile_rows - 1; i++ )
				pps.row_heights [ i ] = static_cast < int32_t > ( avc_ue ( from ) ) + 1;
		}

		pps.filter_across_tiles = base::bits_take ( from, 1 ) != 0;
	}

	pps.filter_across_slices = base::bits_take ( from, 1 ) != 0;

	if ( base::bits_take ( from, 1 ) ) {
		pps.deblock_override = base::bits_take ( from, 1 ) != 0;
		pps.deblock_off = base::bits_take ( from, 1 ) != 0;

		if ( !pps.deblock_off ) {
			pps.beta_offset = avc_se ( from ) * 2;
			pps.tc_offset = avc_se ( from ) * 2;
		}
	}

	pps.scaling_present = base::bits_take ( from, 1 ) != 0;

	if ( pps.scaling_present && !hevc_scaling_data ( from, pps.scaling ) )
		return false;

	pps.list_modification = base::bits_take ( from, 1 ) != 0;
	pps.merge_level = static_cast < int32_t > ( avc_ue ( from ) ) + 2;
	pps.header_extension = base::bits_take ( from, 1 ) != 0;

	if ( base::bits_take ( from, 1 ) ) {
		bool range = base::bits_take ( from, 1 ) != 0;
		const hevc_sps& sps = decoder.sequences [ pps.sps_id ];

		base::bits_skip ( from, 7 );

		if ( range && sps.valid && sps.profile >= 4 ) {
			if ( pps.transform_skip )
				pps.log2_max_skip = static_cast < int32_t > ( avc_ue ( from ) ) + 2;

			pps.cross_component = base::bits_take ( from, 1 ) != 0;
			pps.chroma_qp_lists = base::bits_take ( from, 1 ) != 0;

			if ( pps.chroma_qp_lists ) {
				pps.chroma_qp_depth = static_cast < int32_t > ( avc_ue ( from ) );
				pps.chroma_list_size = static_cast < int32_t > ( avc_ue ( from ) ) + 1;

				if ( pps.chroma_list_size > 6 )
					return false;

				for ( int32_t i = 0; i < pps.chroma_list_size; i++ ) {
					pps.cb_list [ i ] = avc_se ( from );
					pps.cr_list [ i ] = avc_se ( from );
				}
			}

			pps.sao_shift_luma = static_cast < int32_t > ( avc_ue ( from ) );
			pps.sao_shift_chroma = static_cast < int32_t > ( avc_ue ( from ) );
		}
	}

	pps.valid = !from.failed;

	return pps.valid;
}

bool media::hevc_activate ( hevc_decoder& decoder ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_pps& pps = *decoder.pps;
	int32_t cols = sps.ctb_cols;
	int32_t rows = sps.ctb_rows;
	int32_t widths [ 64 ] = { };
	int32_t heights [ 64 ] = { };

	if ( pps.tile_cols > cols || pps.tile_rows > rows )
		return false;

	if ( pps.uniform ) {
		for ( int32_t i = 0; i < pps.tile_cols; i++ )
			widths [ i ] = ( ( i + 1 ) * cols ) / pps.tile_cols - ( i * cols ) / pps.tile_cols;

		for ( int32_t j = 0; j < pps.tile_rows; j++ )
			heights [ j ] = ( ( j + 1 ) * rows ) / pps.tile_rows - ( j * rows ) / pps.tile_rows;
	} else {
		int32_t left = cols;
		int32_t top = rows;

		for ( int32_t i = 0; i < pps.tile_cols - 1; i++ ) {
			widths [ i ] = pps.col_widths [ i ];
			left -= widths [ i ];
		}

		for ( int32_t j = 0; j < pps.tile_rows - 1; j++ ) {
			heights [ j ] = pps.row_heights [ j ];
			top -= heights [ j ];
		}

		if ( left <= 0 || top <= 0 )
			return false;

		widths [ pps.tile_cols - 1 ] = left;
		heights [ pps.tile_rows - 1 ] = top;
	}

	decoder.col_bounds.resize ( pps.tile_cols + 1 );
	decoder.row_bounds.resize ( pps.tile_rows + 1 );
	decoder.col_bounds [ 0 ] = 0;
	decoder.row_bounds [ 0 ] = 0;

	for ( int32_t i = 0; i < pps.tile_cols; i++ )
		decoder.col_bounds [ i + 1 ] = decoder.col_bounds [ i ] + widths [ i ];

	for ( int32_t j = 0; j < pps.tile_rows; j++ )
		decoder.row_bounds [ j + 1 ] = decoder.row_bounds [ j ] + heights [ j ];

	int32_t total = cols * rows;

	decoder.rs_to_ts.resize ( total );
	decoder.ts_to_rs.resize ( total );
	decoder.tile_id.resize ( total );

	for ( int32_t rs = 0; rs < total; rs++ ) {
		int32_t x = rs % cols;
		int32_t y = rs / cols;
		int32_t tile_x = 0;
		int32_t tile_y = 0;

		for ( int32_t i = 0; i < pps.tile_cols; i++ )
			if ( x >= decoder.col_bounds [ i ] )
				tile_x = i;

		for ( int32_t j = 0; j < pps.tile_rows; j++ )
			if ( y >= decoder.row_bounds [ j ] )
				tile_y = j;

		int32_t ts = 0;

		for ( int32_t i = 0; i < tile_x; i++ )
			ts += heights [ tile_y ] * widths [ i ];

		for ( int32_t j = 0; j < tile_y; j++ )
			ts += cols * heights [ j ];

		ts += ( y - decoder.row_bounds [ tile_y ] ) * widths [ tile_x ] + x - decoder.col_bounds [ tile_x ];
		decoder.rs_to_ts [ rs ] = ts;
		decoder.ts_to_rs [ ts ] = rs;
	}

	int32_t tile = 0;

	for ( int32_t j = 0; j < pps.tile_rows; j++ ) {
		for ( int32_t i = 0; i < pps.tile_cols; i++ ) {
			for ( int32_t y = decoder.row_bounds [ j ]; y < decoder.row_bounds [ j + 1 ]; y++ )
				for ( int32_t x = decoder.col_bounds [ i ]; x < decoder.col_bounds [ i + 1 ]; x++ )
					decoder.tile_id [ decoder.rs_to_ts [ y * cols + x ] ] = tile;

			tile++;
		}
	}

	int32_t shift = sps.log2_ctb - sps.log2_min_tb;
	int32_t tb_cols = cols << shift;
	int32_t tb_rows = rows << shift;

	decoder.min_tb_cols = tb_cols;
	decoder.min_tb_zs.resize ( tb_cols * tb_rows );

	for ( int32_t y = 0; y < tb_rows; y++ ) {
		for ( int32_t x = 0; x < tb_cols; x++ ) {
			int32_t rs = ( y >> shift ) * cols + ( x >> shift );
			int32_t value = decoder.rs_to_ts [ rs ] << ( shift * 2 );

			for ( int32_t i = 0; i < shift; i++ ) {
				int32_t m = 1 << i;

				value += ( m & x ? m * m : 0 ) + ( m & y ? 2 * m * m : 0 );
			}

			decoder.min_tb_zs [ y * tb_cols + x ] = value;
		}
	}

	return true;
}