#pragma once

#include "media/video/av1/av1_state/av1_state.h"

namespace media {
	int32_t av1_align ( int32_t value, int32_t to );

	void av1_alloc_planes ( av1_frame& frame, int32_t width, int32_t height, int32_t alloc_width, int32_t alloc_height, int32_t depth, int32_t sub_x, int32_t sub_y, bool mono );

	void av1_copy_frame ( av1_frame& into, const av1_frame& from );

	int32_t av1_free_slot ( const av1_decoder& decoder );

	bool av1_setup_frame ( av1_decoder& decoder );

	void av1_clear_above ( av1_decoder& decoder, av1_lane& lane );

	void av1_clear_left ( av1_decoder& decoder, av1_lane& lane );

	void av1_clear_cdef ( av1_decoder& decoder, int32_t row, int32_t col );

	bool av1_decode_tile ( av1_decoder& decoder, av1_lane& lane );

	struct av1_tile_job {
		av1_decoder* decoder = nullptr;
	};

	void av1_tile_lanes ( void* context, int32_t first, int32_t last );

	void av1_lane_size ( av1_decoder& decoder, av1_lane& lane );

	bool av1_tile_group ( av1_decoder& decoder, const uint8_t* data, int64_t size );

	void av1_post_filters ( av1_decoder& decoder );

	void av1_update_refs ( av1_decoder& decoder, int32_t slot );

	void av1_finish_frame ( av1_decoder& decoder );

	bool av1_show_existing ( av1_decoder& decoder );

	void av1_set_output ( av1_decoder& decoder, int32_t slot );

	bool av1_decode_unit ( av1_decoder& decoder, const uint8_t* data, int64_t size );

	const av1_frame* av1_output ( const av1_decoder& decoder );

	void av1_release ( av1_decoder& decoder );

	void av1_frame_md5 ( const av1_frame& frame, uint8_t* digest );

	struct av1_rgba_job {
		const av1_frame* frame = nullptr;
		uint8_t* rgba = nullptr;
	};

	void av1_to_rgba ( const av1_frame& frame, uint8_t* rgba );

	void av1_rgba_rows ( void* context, int32_t first, int32_t last );
}