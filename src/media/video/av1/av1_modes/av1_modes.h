#pragma once

#include "media/video/av1/av1_state/av1_state.h"

namespace media {
	av1_mi& av1_mi_at ( av1_decoder& decoder, int32_t row, int32_t col );

	bool av1_inside ( const av1_decoder& decoder, const av1_lane& lane, int32_t row, int32_t col );

	bool av1_feature ( const av1_decoder& decoder, int32_t segment, int32_t feature );

	int32_t av1_read ( av1_decoder& decoder, av1_lane& lane, uint16_t* cdf, int32_t count );

	int32_t av1_read_ns ( av1_decoder& decoder, av1_lane& lane, int32_t count );

	int32_t av1_neg_deinterleave ( int32_t diff, int32_t reference, int32_t top );

	void av1_read_segment_id ( av1_decoder& decoder, av1_lane& lane );

	void av1_read_skip ( av1_decoder& decoder, av1_lane& lane );

	void av1_read_cdef ( av1_decoder& decoder, av1_lane& lane );

	void av1_read_delta_q ( av1_decoder& decoder, av1_lane& lane );

	void av1_read_delta_lf ( av1_decoder& decoder, av1_lane& lane );

	void av1_read_cfl ( av1_decoder& decoder, av1_lane& lane );

	bool av1_cfl_allowed ( const av1_decoder& decoder, const av1_lane& lane );

	void av1_read_uv ( av1_decoder& decoder, av1_lane& lane );

	int32_t av1_palette_cache ( av1_decoder& decoder, av1_lane& lane, int32_t plane, uint16_t* cache );

	void av1_sort_colors ( uint16_t* colors, int32_t count );

	void av1_palette_mode_info ( av1_decoder& decoder, av1_lane& lane );

	void av1_filter_intra_info ( av1_decoder& decoder, av1_lane& lane );

	void av1_intra_frame_info ( av1_decoder& decoder, av1_lane& lane );

	void av1_inter_segment_id ( av1_decoder& decoder, av1_lane& lane, bool pre_skip );

	int32_t av1_predicted_segment ( const av1_decoder& decoder, const av1_lane& lane );

	void av1_count_refs ( av1_decoder& decoder, av1_lane& lane, int32_t* counts );

	int32_t av1_vote ( int32_t a, int32_t b );

	int32_t av1_comp_mode_context ( av1_decoder& decoder, av1_lane& lane );

	int32_t av1_comp_ref_type_context ( av1_decoder& decoder, av1_lane& lane );

	void av1_read_ref_frames ( av1_decoder& decoder, av1_lane& lane );

	bool av1_has_nearmv ( int32_t mode );

	void av1_read_drl ( av1_decoder& decoder, av1_lane& lane );

	void av1_read_interintra ( av1_decoder& decoder, av1_lane& lane, bool compound );

	void av1_read_motion_mode ( av1_decoder& decoder, av1_lane& lane, bool compound );

	void av1_read_compound_type ( av1_decoder& decoder, av1_lane& lane, bool compound );

	bool av1_needs_interp ( const av1_decoder& decoder, const av1_lane& lane );

	int32_t av1_interp_context ( av1_decoder& decoder, av1_lane& lane, int32_t direction );

	void av1_inter_block_info ( av1_decoder& decoder, av1_lane& lane );

	void av1_intra_block_info ( av1_decoder& decoder, av1_lane& lane );

	void av1_inter_frame_info ( av1_decoder& decoder, av1_lane& lane );
}