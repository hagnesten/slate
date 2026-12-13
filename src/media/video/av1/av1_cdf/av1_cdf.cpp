#include "media/video/av1/av1_cdf/av1_cdf.h"
#include "media/video/av1/av1_tables/av1_tables.h"
#include "base/memory/memory.h"

void media::av1_init_mode_cdfs ( av1_cdfs& into ) {
	base::copy ( into.kf_y_mode, av1_kf_y_mode_cdf, sizeof ( into.kf_y_mode ) );
	base::copy ( into.y_mode, av1_if_y_mode_cdf, sizeof ( into.y_mode ) );
	base::copy ( into.uv_mode, av1_uv_mode_cdf, sizeof ( into.uv_mode ) );
	base::copy ( into.angle_delta, av1_angle_delta_cdf, sizeof ( into.angle_delta ) );
	base::copy ( into.intrabc, av1_intrabc_cdf, sizeof ( into.intrabc ) );
	base::copy ( into.partition, av1_partition_cdf, sizeof ( into.partition ) );
	base::copy ( into.interp, av1_switchable_interp_cdf, sizeof ( into.interp ) );
	base::copy ( into.motion_mode, av1_motion_mode_cdf, sizeof ( into.motion_mode ) );
	base::copy ( into.obmc, av1_obmc_cdf, sizeof ( into.obmc ) );
	base::copy ( into.cfl_sign, av1_cfl_sign_cdf, sizeof ( into.cfl_sign ) );
	base::copy ( into.cfl_alpha, av1_cfl_alpha_cdf, sizeof ( into.cfl_alpha ) );
	base::copy ( into.comp_bwdref, av1_comp_bwdref_cdf, sizeof ( into.comp_bwdref ) );
	base::copy ( into.comp_group, av1_comp_group_idx_cdfs, sizeof ( into.comp_group ) );
	base::copy ( into.comp_inter, av1_comp_inter_cdf, sizeof ( into.comp_inter ) );
	base::copy ( into.comp_ref, av1_comp_ref_cdf, sizeof ( into.comp_ref ) );
	base::copy ( into.comp_ref_type, av1_comp_ref_type_cdf, sizeof ( into.comp_ref_type ) );
	base::copy ( into.compound_idx, av1_compound_idx_cdfs, sizeof ( into.compound_idx ) );
	base::copy ( into.compound_type, av1_compound_type_cdf, sizeof ( into.compound_type ) );
	base::copy ( into.delta_lf, av1_delta_lf_cdf, sizeof ( into.delta_lf ) );
	base::copy ( into.delta_lf_multi, av1_delta_lf_multi_cdf, sizeof ( into.delta_lf_multi ) );
	base::copy ( into.delta_q, av1_delta_q_cdf, sizeof ( into.delta_q ) );
	base::copy ( into.drl, av1_drl_cdf, sizeof ( into.drl ) );
	base::copy ( into.filter_intra, av1_filter_intra_cdfs, sizeof ( into.filter_intra ) );
	base::copy ( into.filter_intra_mode, av1_filter_intra_mode_cdf, sizeof ( into.filter_intra_mode ) );
	base::copy ( into.compound_mode, av1_inter_compound_mode_cdf, sizeof ( into.compound_mode ) );
	base::copy ( into.inter_tx, av1_inter_ext_tx_cdf, sizeof ( into.inter_tx ) );
	base::copy ( into.interintra, av1_interintra_cdf, sizeof ( into.interintra ) );
	base::copy ( into.interintra_mode, av1_interintra_mode_cdf, sizeof ( into.interintra_mode ) );
	base::copy ( into.intra_tx, av1_intra_ext_tx_cdf, sizeof ( into.intra_tx ) );
	base::copy ( into.intra_inter, av1_intra_inter_cdf, sizeof ( into.intra_inter ) );
	base::copy ( into.newmv, av1_newmv_cdf, sizeof ( into.newmv ) );
	base::copy ( into.palette_uv_color, av1_palette_uv_color_index_cdf, sizeof ( into.palette_uv_color ) );
	base::copy ( into.palette_uv_mode, av1_palette_uv_mode_cdf, sizeof ( into.palette_uv_mode ) );
	base::copy ( into.palette_uv_size, av1_palette_uv_size_cdf, sizeof ( into.palette_uv_size ) );
	base::copy ( into.palette_y_color, av1_palette_y_color_index_cdf, sizeof ( into.palette_y_color ) );
	base::copy ( into.palette_y_mode, av1_palette_y_mode_cdf, sizeof ( into.palette_y_mode ) );
	base::copy ( into.palette_y_size, av1_palette_y_size_cdf, sizeof ( into.palette_y_size ) );
	base::copy ( into.refmv, av1_refmv_cdf, sizeof ( into.refmv ) );
	base::copy ( into.segment_pred, av1_segment_pred_cdf, sizeof ( into.segment_pred ) );
	base::copy ( into.sgrproj, av1_sgrproj_restore_cdf, sizeof ( into.sgrproj ) );
	base::copy ( into.single_ref, av1_single_ref_cdf, sizeof ( into.single_ref ) );
	base::copy ( into.skip_mode, av1_skip_mode_cdfs, sizeof ( into.skip_mode ) );
	base::copy ( into.skip, av1_skip_txfm_cdfs, sizeof ( into.skip ) );
	base::copy ( into.segment_tree, av1_spatial_pred_seg_tree_cdf, sizeof ( into.segment_tree ) );
	base::copy ( into.restore_type, av1_switchable_restore_cdf, sizeof ( into.restore_type ) );
	base::copy ( into.tx_size, av1_tx_size_cdf, sizeof ( into.tx_size ) );
	base::copy ( into.txfm_split, av1_txfm_partition_cdf, sizeof ( into.txfm_split ) );
	base::copy ( into.uni_comp_ref, av1_uni_comp_ref_cdf, sizeof ( into.uni_comp_ref ) );
	base::copy ( into.wedge_index, av1_wedge_idx_cdf, sizeof ( into.wedge_index ) );
	base::copy ( into.wedge_interintra, av1_wedge_interintra_cdf, sizeof ( into.wedge_interintra ) );
	base::copy ( into.wiener, av1_wiener_restore_cdf, sizeof ( into.wiener ) );
	base::copy ( into.zeromv, av1_zeromv_cdf, sizeof ( into.zeromv ) );

	for ( int32_t ctx = 0; ctx < 2; ctx++ ) {
		base::copy ( into.mv_joints [ ctx ], av1_mv_joints_cdf, sizeof ( into.mv_joints [ ctx ] ) );
		base::copy ( into.mv_class [ ctx ], av1_mv_class_cdf, sizeof ( into.mv_class [ ctx ] ) );
		base::copy ( into.mv_class0_fp [ ctx ], av1_mv_class0_fp_cdf, sizeof ( into.mv_class0_fp [ ctx ] ) );
		base::copy ( into.mv_fp [ ctx ], av1_mv_fp_cdf, sizeof ( into.mv_fp [ ctx ] ) );
		base::copy ( into.mv_sign [ ctx ], av1_mv_sign_cdf, sizeof ( into.mv_sign [ ctx ] ) );
		base::copy ( into.mv_class0_hp [ ctx ], av1_mv_class0_hp_cdf, sizeof ( into.mv_class0_hp [ ctx ] ) );
		base::copy ( into.mv_hp [ ctx ], av1_mv_hp_cdf, sizeof ( into.mv_hp [ ctx ] ) );
		base::copy ( into.mv_class0 [ ctx ], av1_mv_class0_cdf, sizeof ( into.mv_class0 [ ctx ] ) );
		base::copy ( into.mv_bits [ ctx ], av1_mv_bits_cdf, sizeof ( into.mv_bits [ ctx ] ) );
	}
}

void media::av1_init_coef_cdfs ( av1_cdfs& into, int32_t base_q ) {
	int32_t index = base_q <= 20 ? 0 : base_q <= 60 ? 1 : base_q <= 120 ? 2 : 3;

	base::copy ( into.base_eob, av1_coeff_base_eob_multi_cdfs [ index ], sizeof ( into.base_eob ) );
	base::copy ( into.base, av1_coeff_base_multi_cdfs [ index ], sizeof ( into.base ) );
	base::copy ( into.lps, av1_coeff_lps_multi_cdfs [ index ], sizeof ( into.lps ) );
	base::copy ( into.dc_sign, av1_dc_sign_cdfs [ index ], sizeof ( into.dc_sign ) );
	base::copy ( into.eob_extra, av1_eob_extra_cdfs [ index ], sizeof ( into.eob_extra ) );
	base::copy ( into.eob16, av1_eob_multi16_cdfs [ index ], sizeof ( into.eob16 ) );
	base::copy ( into.eob32, av1_eob_multi32_cdfs [ index ], sizeof ( into.eob32 ) );
	base::copy ( into.eob64, av1_eob_multi64_cdfs [ index ], sizeof ( into.eob64 ) );
	base::copy ( into.eob128, av1_eob_multi128_cdfs [ index ], sizeof ( into.eob128 ) );
	base::copy ( into.eob256, av1_eob_multi256_cdfs [ index ], sizeof ( into.eob256 ) );
	base::copy ( into.eob512, av1_eob_multi512_cdfs [ index ], sizeof ( into.eob512 ) );
	base::copy ( into.eob1024, av1_eob_multi1024_cdfs [ index ], sizeof ( into.eob1024 ) );
	base::copy ( into.txb_skip, av1_txb_skip_cdfs [ index ], sizeof ( into.txb_skip ) );
}

void media::av1_reset_counts ( av1_cdfs& into ) {
	uint16_t* values = reinterpret_cast < uint16_t* > ( &into );
	int32_t count = static_cast < int32_t > ( sizeof ( av1_cdfs ) / sizeof ( uint16_t ) );

	for ( int32_t i = 0; i + 1 < count; i++ )
		if ( values [ i ] == 32768 )
			values [ i + 1 ] = 0;
}