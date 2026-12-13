#pragma once

#include "media/video/hevc/hevc_state/hevc_state.h"

namespace media {
	void hevc_sao_syntax ( hevc_decoder& decoder, int32_t rx, int32_t ry );

	void hevc_start_group ( hevc_decoder& decoder, int32_t x, int32_t y );

	int32_t hevc_unit_qp ( const hevc_decoder& decoder );

	int32_t hevc_component_qp ( const hevc_decoder& decoder, const hevc_unit& unit, int32_t c );

	void hevc_mark_edge ( hevc_decoder& decoder, bool vertical, int32_t x, int32_t y, int32_t length, uint8_t value );

	bool hevc_edge_open ( const hevc_decoder& decoder, bool vertical, int32_t x, int32_t y );

	void hevc_fill_cells ( hevc_decoder& decoder, int32_t x, int32_t y, int32_t width, int32_t height, uint8_t set, uint8_t clear );

	int32_t hevc_luma_mode ( hevc_decoder& decoder, int32_t x, int32_t y, bool predicted, int32_t index, int32_t remainder );

	int32_t hevc_chroma_from ( const hevc_decoder& decoder, int32_t syntax, int32_t luma );

	bool hevc_pcm_samples ( hevc_decoder& decoder, const hevc_unit& unit );

	void hevc_add_residual ( hevc_decoder& decoder, int32_t c, int32_t x, int32_t y, int32_t size, const int32_t* residual );

	void hevc_block_residual ( hevc_decoder& decoder, const hevc_unit& unit, int32_t c, int32_t x, int32_t y, int32_t log2, int32_t mode, bool coded, bool cross );

	int32_t hevc_cross_scale ( hevc_decoder& decoder, int32_t c );

	int32_t hevc_part_index ( const hevc_unit& unit, int32_t x, int32_t y );

	bool hevc_transform_unit ( hevc_decoder& decoder, hevc_unit& unit, int32_t x0, int32_t y0, int32_t xb, int32_t yb, int32_t log2, int32_t depth, int32_t index, bool luma, const bool* cb, const bool* cr, const bool* parent_cb, const bool* parent_cr );

	bool hevc_transform_tree ( hevc_decoder& decoder, hevc_unit& unit, int32_t x0, int32_t y0, int32_t xb, int32_t yb, int32_t log2, int32_t depth, int32_t index, int32_t top_depth, const bool* parent_cb, const bool* parent_cr );

	bool hevc_coding_unit ( hevc_decoder& decoder, int32_t x0, int32_t y0, int32_t log2, int32_t depth );

	bool hevc_coding_quadtree ( hevc_decoder& decoder, int32_t x0, int32_t y0, int32_t log2, int32_t depth );

	void hevc_pick_contexts ( hevc_decoder& decoder, int32_t ts, bool slice_start );

	bool hevc_slice_data ( hevc_decoder& decoder, const uint8_t* data, int64_t size );
}