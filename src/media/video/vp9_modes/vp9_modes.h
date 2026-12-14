#pragma once

#include "media/video/vp9/vp9.h"

namespace media {
	const vp9_block* vp9_above ( const vp9_decoder& with, int32_t mi_row, int32_t mi_col );

	const vp9_block* vp9_left ( const vp9_decoder& with, vp9_lane& lane, int32_t mi_row, int32_t mi_col );

	int32_t vp9_sub_mode ( const vp9_block& info, int32_t block );

	int32_t vp9_read_segment ( vp9_decoder& into, vp9_lane& lane, int32_t mi_row, int32_t mi_col, int32_t x_mis, int32_t y_mis, bool intra, vp9_block& info );

	int32_t vp9_read_tx ( vp9_decoder& into, vp9_lane& lane, const vp9_block& info, const vp9_block* above, const vp9_block* left, bool allow );

	void vp9_read_intra_frame ( vp9_decoder& into, vp9_lane& lane, vp9_block& info, const vp9_block* above, const vp9_block* left );

	void vp9_read_intra_block ( vp9_decoder& into, vp9_lane& lane, vp9_block& info );

	int32_t vp9_read_component ( vp9_decoder& into, vp9_lane& lane, int32_t which, bool hp );

	bool vp9_read_mv ( vp9_decoder& into, vp9_lane& lane, vp9_mv& mv, vp9_mv reference );

	void vp9_count_component ( vp9_decoder& into, vp9_lane& lane, int32_t which, int32_t value );

	void vp9_read_refs ( vp9_decoder& into, vp9_lane& lane, vp9_block& info, const vp9_block* above, const vp9_block* left );

	bool vp9_inside ( const vp9_decoder& with, vp9_lane& lane, int32_t mi_row, int32_t mi_col, int32_t row, int32_t col );

	vp9_mv vp9_clamp_ref ( const vp9_decoder& with, vp9_mv mv, const vp9_block& info, int32_t mi_row, int32_t mi_col, int32_t border );

	void vp9_lower_precision ( vp9_mv& mv, bool allow_hp );

	bool vp9_add_ref ( vp9_mv mv, vp9_mv* list, int32_t& count, bool early );

	vp9_mv vp9_flip ( vp9_mv mv, bool flip );

	int32_t vp9_find_refs ( const vp9_decoder& with, vp9_lane& lane, const vp9_block& info, int32_t mode, int32_t frame, int32_t mi_row, int32_t mi_col, int32_t block, vp9_mv* list );

	vp9_mv vp9_sub_best ( const vp9_decoder& with, vp9_lane& lane, const vp9_block& info, int32_t mode, int32_t block, int32_t ref, int32_t mi_row, int32_t mi_col );

	bool vp9_read_inter_block ( vp9_decoder& into, vp9_lane& lane, vp9_block& info, int32_t mi_row, int32_t mi_col, const vp9_block* above, const vp9_block* left );

	bool vp9_read_modes ( vp9_decoder& into, vp9_lane& lane, vp9_block& info, int32_t mi_row, int32_t mi_col, int32_t x_mis, int32_t y_mis );
}