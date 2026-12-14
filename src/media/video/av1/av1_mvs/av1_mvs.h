#pragma once

#include "media/video/av1/av1_state/av1_state.h"

namespace media {
	void av1_lower_precision ( int32_t* mv, bool high_precision, bool integer );

	void av1_global_vector ( const av1_decoder& decoder, const av1_lane& lane, int32_t ref, int32_t* mv );

	bool av1_top_right ( const av1_decoder& decoder, const av1_lane& lane );

	bool av1_global_block ( const av1_decoder& decoder, const av1_mi& candidate, int32_t ref );

	void av1_add_candidate ( av1_decoder& decoder, av1_lane& lane, const av1_mi& candidate, int32_t weight, int32_t& matches, int32_t& new_mvs );

	void av1_scan_row ( av1_decoder& decoder, av1_lane& lane, int32_t offset, int32_t max_offset, int32_t& processed, int32_t& matches, int32_t& new_mvs );

	void av1_scan_col ( av1_decoder& decoder, av1_lane& lane, int32_t offset, int32_t max_offset, int32_t& processed, int32_t& matches, int32_t& new_mvs );

	void av1_scan_point ( av1_decoder& decoder, av1_lane& lane, int32_t row_offset, int32_t col_offset, int32_t& matches, int32_t& new_mvs );

	void av1_project ( int32_t* out, const int16_t* mv, int32_t numerator, int32_t denominator );

	bool av1_add_temporal ( av1_decoder& decoder, av1_lane& lane, int32_t row, int32_t col, int32_t& mode_context );

	void av1_extra_search ( av1_decoder& decoder, av1_lane& lane );

	void av1_clamp_stack ( av1_decoder& decoder, av1_lane& lane );

	void av1_find_mv_stack ( av1_decoder& decoder, av1_lane& lane, bool compound );

	int32_t av1_read_mv_component ( av1_decoder& decoder, av1_lane& lane, int32_t context, int32_t component, bool subpel, bool high );

	void av1_read_mv ( av1_decoder& decoder, av1_lane& lane, int32_t list, const int32_t* reference );

	void av1_assign_mv ( av1_decoder& decoder, av1_lane& lane, bool compound );

	bool av1_scaled ( const av1_decoder& decoder, int32_t ref );

	bool av1_overlappable ( av1_decoder& decoder, av1_lane& lane );

	void av1_add_sample ( av1_decoder& decoder, av1_lane& lane, int32_t row_offset, int32_t col_offset );

	void av1_find_warp_samples ( av1_decoder& decoder, av1_lane& lane );

	bool av1_motion_projection ( av1_decoder& decoder, int32_t source, int32_t direction );

	void av1_motion_field ( av1_decoder& decoder );

	void av1_store_motion ( av1_decoder& decoder );
}