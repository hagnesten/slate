#pragma once

#include "media/video/av1/av1_state/av1_state.h"

namespace media {
	uint32_t av1_leb128 ( base::bits_in& from );

	uint32_t av1_uvlc ( base::bits_in& from );

	int32_t av1_su ( base::bits_in& from, int32_t bits );

	int32_t av1_ns ( base::bits_in& from, int32_t count );

	int32_t av1_relative_distance ( const av1_decoder& decoder, int32_t a, int32_t b );

	int32_t av1_tile_log2 ( int32_t block, int32_t target );

	bool av1_color_config ( av1_sequence& sequence, base::bits_in& from );

	bool av1_sequence_header ( av1_decoder& decoder, base::bits_in& from );

	void av1_superres ( av1_decoder& decoder, base::bits_in& from );

	void av1_frame_size ( av1_decoder& decoder, base::bits_in& from );

	void av1_render_size ( av1_decoder& decoder, base::bits_in& from );

	void av1_size_with_refs ( av1_decoder& decoder, base::bits_in& from );

	bool av1_tile_info ( av1_decoder& decoder, base::bits_in& from );

	int32_t av1_delta_q ( base::bits_in& from );

	void av1_quantization ( av1_decoder& decoder, base::bits_in& from );

	void av1_segmentation_params ( av1_decoder& decoder, base::bits_in& from );

	int32_t av1_qindex ( const av1_decoder& decoder, bool ignore_delta, int32_t segment, int32_t current );

	void av1_loop_filter_params ( av1_decoder& decoder, base::bits_in& from );

	void av1_cdef_params ( av1_decoder& decoder, base::bits_in& from );

	void av1_lr_params ( av1_decoder& decoder, base::bits_in& from );

	void av1_skip_mode_params ( av1_decoder& decoder, base::bits_in& from );

	int32_t av1_inverse_recenter ( int32_t r, int32_t v );

	int32_t av1_subexp ( base::bits_in& from, int32_t count );

	int32_t av1_signed_subexp ( base::bits_in& from, int32_t low, int32_t high, int32_t reference );

	void av1_global_motion ( av1_decoder& decoder, base::bits_in& from );

	void av1_film_grain_params ( av1_decoder& decoder, base::bits_in& from );

	void av1_set_frame_refs ( av1_decoder& decoder, int32_t last, int32_t gold );

	void av1_past_independence ( av1_decoder& decoder );

	void av1_load_previous ( av1_decoder& decoder );

	bool av1_frame_header ( av1_decoder& decoder, base::bits_in& from );
}