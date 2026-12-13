#include "media/video/vp9_probs/vp9_probs.h"
#include "media/video/vp9_tables/vp9_tables.h"
#include "media/video/vp9_lookup/vp9_lookup.h"
#include "base/memory/memory.h"

void media::vp9_probs_defaults ( vp9_probs& into ) {
	base::copy ( into.tx8, vp9_default_tx_probs_8, sizeof ( into.tx8 ) );
	base::copy ( into.tx16, vp9_default_tx_probs_16, sizeof ( into.tx16 ) );
	base::copy ( into.tx32, vp9_default_tx_probs_32, sizeof ( into.tx32 ) );
	base::copy ( into.coef [ 0 ], vp9_default_coef_probs_4, sizeof ( into.coef [ 0 ] ) );
	base::copy ( into.coef [ 1 ], vp9_default_coef_probs_8, sizeof ( into.coef [ 1 ] ) );
	base::copy ( into.coef [ 2 ], vp9_default_coef_probs_16, sizeof ( into.coef [ 2 ] ) );
	base::copy ( into.coef [ 3 ], vp9_default_coef_probs_32, sizeof ( into.coef [ 3 ] ) );
	base::copy ( into.skip, vp9_default_skip_probs, sizeof ( into.skip ) );
	base::copy ( into.inter_mode, vp9_default_inter_mode_probs, sizeof ( into.inter_mode ) );
	base::copy ( into.interp, vp9_default_interp_probs, sizeof ( into.interp ) );
	base::copy ( into.is_inter, vp9_default_intra_inter_probs, sizeof ( into.is_inter ) );
	base::copy ( into.comp_mode, vp9_default_comp_inter_probs, sizeof ( into.comp_mode ) );
	base::copy ( into.single_ref, vp9_default_single_ref_probs, sizeof ( into.single_ref ) );
	base::copy ( into.comp_ref, vp9_default_comp_ref_probs, sizeof ( into.comp_ref ) );
	base::copy ( into.y_mode, vp9_default_y_mode_probs, sizeof ( into.y_mode ) );
	base::copy ( into.uv_mode, vp9_default_uv_mode_probs, sizeof ( into.uv_mode ) );
	base::copy ( into.partition, vp9_default_partition_probs, sizeof ( into.partition ) );
	base::copy ( into.mv_joint, vp9_default_mv_joints, sizeof ( into.mv_joint ) );

	for ( int32_t i = 0; i < 2; i++ ) {
		const uint8_t* part = vp9_default_mv_components [ i ];

		into.mv_sign [ i ] = part [ 0 ];
		base::copy ( into.mv_class [ i ], part + 1, 10 );
		into.mv_class0 [ i ] = part [ 11 ];
		base::copy ( into.mv_bits [ i ], part + 12, 10 );
		base::copy ( into.mv_class0_fr [ i ], part + 22, 6 );
		base::copy ( into.mv_fr [ i ], part + 28, 3 );
		into.mv_class0_hp [ i ] = part [ 31 ];
		into.mv_hp [ i ] = part [ 32 ];
	}
}

void media::vp9_diff_update ( vp8_bools& from, uint8_t& prob ) {
	if ( !vp8_bool ( from, 252 ) )
		return;

	int32_t delta = 0;

	if ( !vp8_bool ( from, 128 ) ) {
		delta = static_cast < int32_t > ( vp8_literal ( from, 4 ) );
	} else if ( !vp8_bool ( from, 128 ) ) {
		delta = static_cast < int32_t > ( vp8_literal ( from, 4 ) ) + 16;
	} else if ( !vp8_bool ( from, 128 ) ) {
		delta = static_cast < int32_t > ( vp8_literal ( from, 5 ) ) + 32;
	} else {
		int32_t value = static_cast < int32_t > ( vp8_literal ( from, 7 ) );

		delta = ( value < 65 ? value : ( value << 1 ) - 65 + vp8_bool ( from, 128 ) ) + 64;
	}

	if ( delta > 254 )
		delta = 254;

	int32_t v = vp9_remap [ delta ];
	int32_t m = prob - 1;
	int32_t result = 0;

	if ( ( m << 1 ) <= 255 ) {
		int32_t recentered = v > 2 * m ? v : ( v & 1 ) ? m - ( ( v + 1 ) >> 1 ) : m + ( v >> 1 );

		result = 1 + recentered;
	} else {
		int32_t mirror = 254 - m;
		int32_t recentered = v > 2 * mirror ? v : ( v & 1 ) ? mirror - ( ( v + 1 ) >> 1 ) : mirror + ( v >> 1 );

		result = 255 - recentered;
	}

	prob = static_cast < uint8_t > ( result );
}

void media::vp9_mv_update ( vp8_bools& from, uint8_t& prob ) {
	if ( vp8_bool ( from, 252 ) )
		prob = static_cast < uint8_t > ( ( vp8_literal ( from, 7 ) << 1 ) | 1 );
}

bool media::vp9_compressed_header ( vp9_decoder& into, const uint8_t* data, int64_t size ) {
	vp8_bools from;
	vp9_probs& probs = into.probs;

	vp8_bools_start ( from, data, size );

	if ( vp8_bool ( from, 128 ) )
		return false;

	if ( into.lossless ) {
		into.tx_mode = 0;
	} else {
		into.tx_mode = static_cast < int32_t > ( vp8_literal ( from, 2 ) );

		if ( into.tx_mode == 3 )
			into.tx_mode += static_cast < int32_t > ( vp8_literal ( from, 1 ) );
	}

	if ( into.tx_mode == 4 ) {
		for ( int32_t i = 0; i < 2; i++ )
			vp9_diff_update ( from, probs.tx8 [ i ] [ 0 ] );

		for ( int32_t i = 0; i < 2; i++ )
			for ( int32_t j = 0; j < 2; j++ )
				vp9_diff_update ( from, probs.tx16 [ i ] [ j ] );

		for ( int32_t i = 0; i < 2; i++ )
			for ( int32_t j = 0; j < 3; j++ )
				vp9_diff_update ( from, probs.tx32 [ i ] [ j ] );
	}

	for ( int32_t tx = 0; tx <= vp9_mode_tx [ into.tx_mode ]; tx++ ) {
		if ( !vp8_literal ( from, 1 ) )
			continue;

		for ( int32_t i = 0; i < 2; i++ )
			for ( int32_t j = 0; j < 2; j++ )
				for ( int32_t k = 0; k < 6; k++ )
					for ( int32_t l = 0; l < ( k == 0 ? 3 : 6 ); l++ )
						for ( int32_t m = 0; m < 3; m++ )
							vp9_diff_update ( from, probs.coef [ tx ] [ i ] [ j ] [ k ] [ l ] [ m ] );
	}

	for ( int32_t i = 0; i < 3; i++ )
		vp9_diff_update ( from, probs.skip [ i ] );

	bool intra = into.key || into.intra_only;

	if ( !intra ) {
		for ( int32_t i = 0; i < 7; i++ )
			for ( int32_t j = 0; j < 3; j++ )
				vp9_diff_update ( from, probs.inter_mode [ i ] [ j ] );

		if ( into.interp == vp9_switchable )
			for ( int32_t i = 0; i < 4; i++ )
				for ( int32_t j = 0; j < 2; j++ )
					vp9_diff_update ( from, probs.interp [ i ] [ j ] );

		for ( int32_t i = 0; i < 4; i++ )
			vp9_diff_update ( from, probs.is_inter [ i ] );

		bool allowed = into.sign_bias [ 2 ] != into.sign_bias [ 1 ] || into.sign_bias [ 3 ] != into.sign_bias [ 1 ];

		into.reference_mode = vp9_single;

		if ( allowed && vp8_literal ( from, 1 ) )
			into.reference_mode = vp8_literal ( from, 1 ) ? vp9_either : vp9_compound;

		if ( into.reference_mode != vp9_single ) {
			if ( into.sign_bias [ 1 ] == into.sign_bias [ 2 ] ) {
				into.fixed_ref = vp9_altref;
				into.var_ref [ 0 ] = vp9_last;
				into.var_ref [ 1 ] = vp9_golden;
			} else if ( into.sign_bias [ 1 ] == into.sign_bias [ 3 ] ) {
				into.fixed_ref = vp9_golden;
				into.var_ref [ 0 ] = vp9_last;
				into.var_ref [ 1 ] = vp9_altref;
			} else {
				into.fixed_ref = vp9_last;
				into.var_ref [ 0 ] = vp9_golden;
				into.var_ref [ 1 ] = vp9_altref;
			}
		}

		if ( into.reference_mode == vp9_either )
			for ( int32_t i = 0; i < 5; i++ )
				vp9_diff_update ( from, probs.comp_mode [ i ] );

		if ( into.reference_mode != vp9_compound ) {
			for ( int32_t i = 0; i < 5; i++ ) {
				vp9_diff_update ( from, probs.single_ref [ i ] [ 0 ] );
				vp9_diff_update ( from, probs.single_ref [ i ] [ 1 ] );
			}
		}

		if ( into.reference_mode != vp9_single )
			for ( int32_t i = 0; i < 5; i++ )
				vp9_diff_update ( from, probs.comp_ref [ i ] );

		for ( int32_t i = 0; i < 4; i++ )
			for ( int32_t j = 0; j < 9; j++ )
				vp9_diff_update ( from, probs.y_mode [ i ] [ j ] );

		for ( int32_t i = 0; i < 16; i++ )
			for ( int32_t j = 0; j < 3; j++ )
				vp9_diff_update ( from, probs.partition [ i ] [ j ] );

		for ( int32_t j = 0; j < 3; j++ )
			vp9_mv_update ( from, probs.mv_joint [ j ] );

		for ( int32_t i = 0; i < 2; i++ ) {
			vp9_mv_update ( from, probs.mv_sign [ i ] );

			for ( int32_t j = 0; j < 10; j++ )
				vp9_mv_update ( from, probs.mv_class [ i ] [ j ] );

			vp9_mv_update ( from, probs.mv_class0 [ i ] );

			for ( int32_t j = 0; j < 10; j++ )
				vp9_mv_update ( from, probs.mv_bits [ i ] [ j ] );
		}

		for ( int32_t i = 0; i < 2; i++ ) {
			for ( int32_t j = 0; j < 2; j++ )
				for ( int32_t k = 0; k < 3; k++ )
					vp9_mv_update ( from, probs.mv_class0_fr [ i ] [ j ] [ k ] );

			for ( int32_t k = 0; k < 3; k++ )
				vp9_mv_update ( from, probs.mv_fr [ i ] [ k ] );
		}

		if ( into.allow_hp ) {
			for ( int32_t i = 0; i < 2; i++ ) {
				vp9_mv_update ( from, probs.mv_class0_hp [ i ] );
				vp9_mv_update ( from, probs.mv_hp [ i ] );
			}
		}
	}

	return true;
}

uint8_t media::vp9_merge ( uint8_t before, uint32_t zero, uint32_t one, uint32_t saturate, uint32_t factor ) {
	uint32_t total = zero + one;
	int32_t prob = 128;

	if ( total ) {
		prob = static_cast < int32_t > ( ( static_cast < uint64_t > ( zero ) * 256 + ( total >> 1 ) ) / total );
		prob = prob > 255 ? 255 : prob < 1 ? 1 : prob;
	}

	uint32_t count = total < saturate ? total : saturate;
	uint32_t weight = factor * count / saturate;

	return static_cast < uint8_t > ( ( before * ( 256 - weight ) + prob * weight + 128 ) >> 8 );
}

uint8_t media::vp9_merge_mode ( uint8_t before, uint32_t zero, uint32_t one ) {
	uint32_t total = zero + one;

	if ( !total )
		return before;

	int32_t prob = static_cast < int32_t > ( ( static_cast < uint64_t > ( zero ) * 256 + ( total >> 1 ) ) / total );

	prob = prob > 255 ? 255 : prob < 1 ? 1 : prob;

	uint32_t weight = vp9_update_factor [ total < 20 ? total : 20 ];

	return static_cast < uint8_t > ( ( before * ( 256 - weight ) + prob * weight + 128 ) >> 8 );
}

uint32_t media::vp9_merge_tree ( const int8_t* tree, int32_t at, const uint8_t* before, const uint32_t* counts, uint8_t* probs ) {
	int32_t left = tree [ at ];
	int32_t right = tree [ at + 1 ];
	uint32_t left_count = left <= 0 ? counts [ -left ] : vp9_merge_tree ( tree, left, before, counts, probs );
	uint32_t right_count = right <= 0 ? counts [ -right ] : vp9_merge_tree ( tree, right, before, counts, probs );

	probs [ at >> 1 ] = vp9_merge_mode ( before [ at >> 1 ], left_count, right_count );

	return left_count + right_count;
}

void media::vp9_adapt_coefficients ( vp9_decoder& into ) {
	const vp9_probs& before = into.contexts [ into.context_index ];
	uint32_t factor = into.key || into.intra_only ? 112 : into.last_key ? 128 : 112;

	for ( int32_t tx = 0; tx < 4; tx++ ) {
		for ( int32_t i = 0; i < 2; i++ ) {
			for ( int32_t j = 0; j < 2; j++ ) {
				for ( int32_t k = 0; k < 6; k++ ) {
					for ( int32_t l = 0; l < ( k == 0 ? 3 : 6 ); l++ ) {
						const uint32_t* count = into.counts.coef [ tx ] [ i ] [ j ] [ k ] [ l ];
						uint32_t branch = into.counts.eob [ tx ] [ i ] [ j ] [ k ] [ l ];
						uint8_t* probs = into.probs.coef [ tx ] [ i ] [ j ] [ k ] [ l ];
						const uint8_t* old = before.coef [ tx ] [ i ] [ j ] [ k ] [ l ];

						probs [ 0 ] = vp9_merge ( old [ 0 ], count [ 3 ], branch - count [ 3 ], 24, factor );
						probs [ 1 ] = vp9_merge ( old [ 1 ], count [ 0 ], count [ 1 ] + count [ 2 ], 24, factor );
						probs [ 2 ] = vp9_merge ( old [ 2 ], count [ 1 ], count [ 2 ], 24, factor );
					}
				}
			}
		}
	}
}

void media::vp9_adapt_modes ( vp9_decoder& into ) {
	const vp9_probs& before = into.contexts [ into.context_index ];
	vp9_probs& probs = into.probs;
	const vp9_counts& counts = into.counts;

	for ( int32_t i = 0; i < 4; i++ )
		probs.is_inter [ i ] = vp9_merge_mode ( before.is_inter [ i ], counts.is_inter [ i ] [ 0 ], counts.is_inter [ i ] [ 1 ] );

	for ( int32_t i = 0; i < 5; i++ ) {
		probs.comp_mode [ i ] = vp9_merge_mode ( before.comp_mode [ i ], counts.comp_mode [ i ] [ 0 ], counts.comp_mode [ i ] [ 1 ] );
		probs.comp_ref [ i ] = vp9_merge_mode ( before.comp_ref [ i ], counts.comp_ref [ i ] [ 0 ], counts.comp_ref [ i ] [ 1 ] );

		for ( int32_t j = 0; j < 2; j++ )
			probs.single_ref [ i ] [ j ] = vp9_merge_mode ( before.single_ref [ i ] [ j ], counts.single_ref [ i ] [ j ] [ 0 ], counts.single_ref [ i ] [ j ] [ 1 ] );
	}

	for ( int32_t i = 0; i < 7; i++ )
		vp9_merge_tree ( vp9_inter_tree, 0, before.inter_mode [ i ], counts.inter_mode [ i ], probs.inter_mode [ i ] );

	for ( int32_t i = 0; i < 4; i++ )
		vp9_merge_tree ( vp9_intra_tree, 0, before.y_mode [ i ], counts.y_mode [ i ], probs.y_mode [ i ] );

	for ( int32_t i = 0; i < 10; i++ )
		vp9_merge_tree ( vp9_intra_tree, 0, before.uv_mode [ i ], counts.uv_mode [ i ], probs.uv_mode [ i ] );

	for ( int32_t i = 0; i < 16; i++ )
		vp9_merge_tree ( vp9_partition_tree, 0, before.partition [ i ], counts.partition [ i ], probs.partition [ i ] );

	if ( into.interp == vp9_switchable )
		for ( int32_t i = 0; i < 4; i++ )
			vp9_merge_tree ( vp9_interp_tree, 0, before.interp [ i ], counts.interp [ i ], probs.interp [ i ] );

	if ( into.tx_mode == 4 ) {
		for ( int32_t i = 0; i < 2; i++ ) {
			const uint32_t* c8 = counts.tx8 [ i ];
			const uint32_t* c16 = counts.tx16 [ i ];
			const uint32_t* c32 = counts.tx32 [ i ];

			probs.tx8 [ i ] [ 0 ] = vp9_merge_mode ( before.tx8 [ i ] [ 0 ], c8 [ 0 ], c8 [ 1 ] );
			probs.tx16 [ i ] [ 0 ] = vp9_merge_mode ( before.tx16 [ i ] [ 0 ], c16 [ 0 ], c16 [ 1 ] + c16 [ 2 ] );
			probs.tx16 [ i ] [ 1 ] = vp9_merge_mode ( before.tx16 [ i ] [ 1 ], c16 [ 1 ], c16 [ 2 ] );
			probs.tx32 [ i ] [ 0 ] = vp9_merge_mode ( before.tx32 [ i ] [ 0 ], c32 [ 0 ], c32 [ 1 ] + c32 [ 2 ] + c32 [ 3 ] );
			probs.tx32 [ i ] [ 1 ] = vp9_merge_mode ( before.tx32 [ i ] [ 1 ], c32 [ 1 ], c32 [ 2 ] + c32 [ 3 ] );
			probs.tx32 [ i ] [ 2 ] = vp9_merge_mode ( before.tx32 [ i ] [ 2 ], c32 [ 2 ], c32 [ 3 ] );
		}
	}

	for ( int32_t i = 0; i < 3; i++ )
		probs.skip [ i ] = vp9_merge_mode ( before.skip [ i ], counts.skip [ i ] [ 0 ], counts.skip [ i ] [ 1 ] );
}

void media::vp9_adapt_motion ( vp9_decoder& into ) {
	const vp9_probs& before = into.contexts [ into.context_index ];
	vp9_probs& probs = into.probs;
	const vp9_counts& counts = into.counts;

	vp9_merge_tree ( vp9_joint_tree, 0, before.mv_joint, counts.mv_joint, probs.mv_joint );

	for ( int32_t i = 0; i < 2; i++ ) {
		probs.mv_sign [ i ] = vp9_merge_mode ( before.mv_sign [ i ], counts.mv_sign [ i ] [ 0 ], counts.mv_sign [ i ] [ 1 ] );
		vp9_merge_tree ( vp9_class_tree, 0, before.mv_class [ i ], counts.mv_class [ i ], probs.mv_class [ i ] );
		vp9_merge_tree ( vp9_class0_tree, 0, &before.mv_class0 [ i ], counts.mv_class0 [ i ], &probs.mv_class0 [ i ] );

		for ( int32_t j = 0; j < 10; j++ )
			probs.mv_bits [ i ] [ j ] = vp9_merge_mode ( before.mv_bits [ i ] [ j ], counts.mv_bits [ i ] [ j ] [ 0 ], counts.mv_bits [ i ] [ j ] [ 1 ] );

		for ( int32_t j = 0; j < 2; j++ )
			vp9_merge_tree ( vp9_fraction_tree, 0, before.mv_class0_fr [ i ] [ j ], counts.mv_class0_fr [ i ] [ j ], probs.mv_class0_fr [ i ] [ j ] );

		vp9_merge_tree ( vp9_fraction_tree, 0, before.mv_fr [ i ], counts.mv_fr [ i ], probs.mv_fr [ i ] );

		if ( into.allow_hp ) {
			probs.mv_class0_hp [ i ] = vp9_merge_mode ( before.mv_class0_hp [ i ], counts.mv_class0_hp [ i ] [ 0 ], counts.mv_class0_hp [ i ] [ 1 ] );
			probs.mv_hp [ i ] = vp9_merge_mode ( before.mv_hp [ i ], counts.mv_hp [ i ] [ 0 ], counts.mv_hp [ i ] [ 1 ] );
		}
	}
}