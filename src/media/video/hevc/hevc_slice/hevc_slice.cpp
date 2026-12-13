#include "media/video/hevc/hevc_slice/hevc_slice.h"
#include "media/video/hevc/hevc_params/hevc_params.h"
#include "media/video/avc/avc_reader/avc_reader.h"
#include "base/math/math.h"

int32_t media::hevc_total_current ( const hevc_slice& slice ) {
	int32_t total = 0;

	for ( int32_t i = 0; i < slice.rps.negatives + slice.rps.positives; i++ )
		if ( slice.rps.used [ i ] )
			total++;

	for ( int32_t i = 0; i < slice.lt_count; i++ )
		if ( slice.lt_used [ i ] )
			total++;

	return total;
}

bool media::hevc_weight_table ( base::bits_in& from, const hevc_sps& sps, hevc_slice& slice ) {
	hevc_weights& weights = slice.weights;

	weights.luma_log2 = static_cast < int32_t > ( avc_ue ( from ) );

	if ( weights.luma_log2 > 7 )
		return false;

	weights.chroma_log2 = weights.luma_log2;

	if ( sps.chroma_array != 0 )
		weights.chroma_log2 += avc_se ( from );

	if ( weights.chroma_log2 < 0 || weights.chroma_log2 > 7 )
		return false;

	int32_t half = 1 << ( sps.high_offsets ? sps.chroma_depth - 1 : 7 );
	int32_t lists = slice.type == hevc_slice_b ? 2 : 1;

	for ( int32_t list = 0; list < lists; list++ ) {
		bool luma_flags [ 16 ] = { };
		bool chroma_flags [ 16 ] = { };

		for ( int32_t i = 0; i < slice.refs [ list ]; i++ )
			luma_flags [ i ] = base::bits_take ( from, 1 ) != 0;

		if ( sps.chroma_array != 0 )
			for ( int32_t i = 0; i < slice.refs [ list ]; i++ )
				chroma_flags [ i ] = base::bits_take ( from, 1 ) != 0;

		for ( int32_t i = 0; i < slice.refs [ list ]; i++ ) {
			weights.luma_weight [ list ] [ i ] = 1 << weights.luma_log2;
			weights.luma_offset [ list ] [ i ] = 0;

			if ( luma_flags [ i ] ) {
				weights.luma_weight [ list ] [ i ] += avc_se ( from );
				weights.luma_offset [ list ] [ i ] = avc_se ( from );
			}

			for ( int32_t j = 0; j < 2; j++ ) {
				weights.chroma_weight [ list ] [ i ] [ j ] = 1 << weights.chroma_log2;
				weights.chroma_offset [ list ] [ i ] [ j ] = 0;
			}

			if ( chroma_flags [ i ] ) {
				for ( int32_t j = 0; j < 2; j++ ) {
					int32_t weight = ( 1 << weights.chroma_log2 ) + avc_se ( from );
					int32_t delta = avc_se ( from );

					weights.chroma_weight [ list ] [ i ] [ j ] = weight;
					weights.chroma_offset [ list ] [ i ] [ j ] = base::clamp ( ( half - ( ( half * weight ) >> weights.chroma_log2 ) ) + delta, -half, half - 1 );
				}
			}
		}
	}

	return !from.failed;
}

bool media::hevc_slice_header ( hevc_decoder& decoder, base::bits_in& from ) {
	hevc_slice& slice = decoder.slice;
	int32_t nal = decoder.nal_type;
	bool first = base::bits_take ( from, 1 ) != 0;
	bool no_output_prior = false;

	if ( nal >= 16 && nal <= 23 )
		no_output_prior = base::bits_take ( from, 1 ) != 0;

	uint32_t pps_id = avc_ue ( from );

	if ( pps_id >= 64 || !decoder.sets [ pps_id ].valid )
		return false;

	const hevc_pps& pps = decoder.sets [ pps_id ];

	if ( !decoder.sequences [ pps.sps_id ].valid )
		return false;

	const hevc_sps& sps = decoder.sequences [ pps.sps_id ];
	bool dependent = false;
	int32_t address = 0;

	if ( !first ) {
		if ( pps.dependent_slices )
			dependent = base::bits_take ( from, 1 ) != 0;

		address = static_cast < int32_t > ( base::bits_take ( from, hevc_ceil_log2 ( sps.ctb_cols * sps.ctb_rows ) ) );

		if ( address >= sps.ctb_cols * sps.ctb_rows )
			return false;
	}

	if ( dependent && ( slice.pps_id != static_cast < int32_t > ( pps_id ) || decoder.current < 0 ) )
		return false;

	if ( !dependent ) {
		slice = hevc_slice ( );
		slice.address_rs = address;
	}

	slice.first = first;
	slice.no_output_prior = no_output_prior;
	slice.pps_id = static_cast < int32_t > ( pps_id );
	slice.dependent = dependent;
	slice.address = address;

	if ( !dependent ) {
		base::bits_skip ( from, pps.extra_bits );
		slice.type = static_cast < int32_t > ( avc_ue ( from ) );

		if ( slice.type > 2 )
			return false;

		if ( pps.output_flag_present )
			slice.output = base::bits_take ( from, 1 ) != 0;

		if ( sps.separate_planes )
			slice.plane = static_cast < int32_t > ( base::bits_take ( from, 2 ) );

		if ( nal != 19 && nal != 20 ) {
			slice.poc_lsb = static_cast < int32_t > ( base::bits_take ( from, sps.poc_bits ) );

			bool from_sps = base::bits_take ( from, 1 ) != 0;

			if ( !from_sps ) {
				if ( !hevc_short_rps ( from, sps.rps, sps.rps_count, sps.rps_count, slice.rps ) )
					return false;
			} else {
				if ( sps.rps_count == 0 )
					return false;

				int32_t index = sps.rps_count > 1 ? static_cast < int32_t > ( base::bits_take ( from, hevc_ceil_log2 ( sps.rps_count ) ) ) : 0;

				if ( index >= sps.rps_count )
					return false;

				slice.rps = sps.rps [ index ];
			}

			if ( sps.long_term ) {
				int32_t from_sps_count = 0;

				if ( sps.lt_count > 0 )
					from_sps_count = static_cast < int32_t > ( avc_ue ( from ) );

				int32_t own = static_cast < int32_t > ( avc_ue ( from ) );

				if ( from_sps_count > sps.lt_count || from_sps_count + own > 32 )
					return false;

				slice.lt_count = from_sps_count + own;

				int32_t cycle = 0;

				for ( int32_t i = 0; i < slice.lt_count; i++ ) {
					if ( i < from_sps_count ) {
						int32_t index = sps.lt_count > 1 ? static_cast < int32_t > ( base::bits_take ( from, hevc_ceil_log2 ( sps.lt_count ) ) ) : 0;

						slice.lt_poc [ i ] = sps.lt_poc [ index ];
						slice.lt_used [ i ] = sps.lt_used [ index ];
					} else {
						slice.lt_poc [ i ] = static_cast < int32_t > ( base::bits_take ( from, sps.poc_bits ) );
						slice.lt_used [ i ] = base::bits_take ( from, 1 ) != 0;
					}

					slice.lt_msb [ i ] = base::bits_take ( from, 1 ) != 0;

					if ( i == 0 || i == from_sps_count )
						cycle = 0;

					if ( slice.lt_msb [ i ] )
						cycle += static_cast < int32_t > ( avc_ue ( from ) );

					slice.lt_cycle [ i ] = cycle;
				}
			}

			if ( sps.temporal_mvp )
				slice.temporal_mvp = base::bits_take ( from, 1 ) != 0;
		}

		if ( sps.sao ) {
			slice.sao_luma = base::bits_take ( from, 1 ) != 0;

			if ( sps.chroma_array != 0 )
				slice.sao_chroma = base::bits_take ( from, 1 ) != 0;
		}

		if ( slice.type != hevc_slice_i ) {
			slice.refs [ 0 ] = pps.ref_default [ 0 ];
			slice.refs [ 1 ] = slice.type == hevc_slice_b ? pps.ref_default [ 1 ] : 0;

			if ( base::bits_take ( from, 1 ) ) {
				slice.refs [ 0 ] = static_cast < int32_t > ( avc_ue ( from ) ) + 1;

				if ( slice.type == hevc_slice_b )
					slice.refs [ 1 ] = static_cast < int32_t > ( avc_ue ( from ) ) + 1;
			}

			if ( slice.refs [ 0 ] > 15 || slice.refs [ 1 ] > 15 )
				return false;

			int32_t total = hevc_total_current ( slice );

			if ( pps.list_modification && total > 1 ) {
				int32_t bits = hevc_ceil_log2 ( total );

				for ( int32_t list = 0; list < ( slice.type == hevc_slice_b ? 2 : 1 ); list++ ) {
					slice.modify [ list ] = base::bits_take ( from, 1 ) != 0;

					if ( slice.modify [ list ] )
						for ( int32_t i = 0; i < slice.refs [ list ]; i++ )
							slice.list_entry [ list ] [ i ] = static_cast < int32_t > ( base::bits_take ( from, bits ) );
				}
			}

			if ( slice.type == hevc_slice_b )
				slice.mvd_l1_zero = base::bits_take ( from, 1 ) != 0;

			if ( pps.cabac_init_present )
				slice.cabac_init = base::bits_take ( from, 1 ) != 0;

			if ( slice.temporal_mvp ) {
				if ( slice.type == hevc_slice_b )
					slice.collocated_l0 = base::bits_take ( from, 1 ) != 0;

				if ( slice.refs [ slice.collocated_l0 ? 0 : 1 ] > 1 )
					slice.collocated_ref = static_cast < int32_t > ( avc_ue ( from ) );

				if ( slice.collocated_ref >= slice.refs [ slice.collocated_l0 ? 0 : 1 ] )
					return false;
			}

			if ( ( pps.weighted && slice.type == hevc_slice_p ) || ( pps.weighted_bi && slice.type == hevc_slice_b ) )
				if ( !hevc_weight_table ( from, sps, slice ) )
					return false;

			slice.max_merge = 5 - static_cast < int32_t > ( avc_ue ( from ) );

			if ( slice.max_merge < 1 || slice.max_merge > 5 )
				return false;
		}

		slice.qp = pps.init_qp + avc_se ( from );

		if ( slice.qp < -6 * ( sps.depth - 8 ) || slice.qp > 51 )
			return false;

		if ( pps.slice_chroma_offsets ) {
			slice.cb_offset = avc_se ( from );
			slice.cr_offset = avc_se ( from );
		}

		if ( pps.chroma_qp_lists )
			slice.chroma_qp_offsets = base::bits_take ( from, 1 ) != 0;

		bool override = false;

		if ( pps.deblock_override )
			override = base::bits_take ( from, 1 ) != 0;

		slice.deblock_off = pps.deblock_off;
		slice.beta_offset = pps.beta_offset;
		slice.tc_offset = pps.tc_offset;

		if ( override ) {
			slice.deblock_off = base::bits_take ( from, 1 ) != 0;

			if ( !slice.deblock_off ) {
				slice.beta_offset = avc_se ( from ) * 2;
				slice.tc_offset = avc_se ( from ) * 2;
			}
		}

		slice.filter_across_slices = pps.filter_across_slices;

		if ( pps.filter_across_slices && ( slice.sao_luma || slice.sao_chroma || !slice.deblock_off ) )
			slice.filter_across_slices = base::bits_take ( from, 1 ) != 0;
	}

	if ( pps.tiles || pps.wpp ) {
		int32_t entries = static_cast < int32_t > ( avc_ue ( from ) );

		if ( entries > sps.ctb_cols * sps.ctb_rows )
			return false;

		if ( entries > 0 ) {
			int32_t bits = static_cast < int32_t > ( avc_ue ( from ) ) + 1;

			if ( bits > 32 )
				return false;

			for ( int32_t i = 0; i < entries; i++ )
				base::bits_skip ( from, bits );
		}
	}

	if ( pps.header_extension ) {
		int32_t length = static_cast < int32_t > ( avc_ue ( from ) );

		base::bits_skip ( from, length * 8 );
	}

	if ( base::bits_take ( from, 1 ) != 1 )
		return false;

	while ( ( from.at & 7 ) != 0 )
		base::bits_skip ( from, 1 );

	slice.data_at = from.at;

	return !from.failed;
}