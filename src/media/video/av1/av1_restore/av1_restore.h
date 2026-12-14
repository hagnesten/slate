#pragma once

#include "media/video/av1/av1_state/av1_state.h"

namespace media {
	constexpr int8_t av1_wiener_min [ 3 ] = { -5, -23, -17 };

	constexpr int8_t av1_wiener_max [ 3 ] = { 10, 8, 46 };

	constexpr int8_t av1_wiener_k [ 3 ] = { 1, 2, 3 };

	constexpr int8_t av1_wiener_mid [ 3 ] = { 3, -7, 15 };

	constexpr int8_t av1_sgr_min [ 2 ] = { -96, -32 };

	constexpr int8_t av1_sgr_max [ 2 ] = { 31, 95 };

	constexpr int8_t av1_sgr_mid [ 2 ] = { -32, 31 };

	struct av1_stripe {
		const uint16_t* cdef = nullptr;
		const uint16_t* before = nullptr;
		int32_t stride = 0;
		int32_t start_y = 0;
		int32_t end_y = 0;
		int32_t end_x = 0;
		int32_t last_y = 0;
	};

	int32_t av1_unit_count ( int32_t unit, int32_t size );

	int32_t av1_lr_sample ( const av1_stripe& stripe, int32_t x, int32_t y );

	void av1_wiener_region ( const av1_decoder& decoder, const av1_stripe& stripe, int32_t plane, int32_t index, int32_t x0, int32_t y0, int32_t w, int32_t h, uint16_t* out );

	void av1_box_region ( const av1_stripe& stripe, int32_t radius, int32_t strength, int32_t depth, int32_t x0, int32_t y0, int32_t w, int32_t h, int32_t* result );

	void av1_sgr_region ( const av1_decoder& decoder, const av1_stripe& stripe, int32_t plane, int32_t index, int32_t x0, int32_t y0, int32_t w, int32_t h, uint16_t* out );

	struct av1_restore_job {
		const av1_decoder* decoder = nullptr;
		av1_stripe stripe;
		uint16_t* out = nullptr;
		int32_t plane = 0;
		int32_t unit = 0;
		int32_t rows = 0;
		int32_t cols = 0;
		int32_t stripe_h = 0;
		int32_t offset = 0;
	};

	void av1_restore_stripes ( void* context, int32_t first, int32_t last );

	void av1_restore_frame ( av1_decoder& decoder, const av1_frame& before, av1_frame& frame );

	void av1_restore_setup ( av1_decoder& decoder );

	void av1_restore_reset ( av1_decoder& decoder, av1_lane& lane );

	int32_t av1_subexp_bool ( av1_decoder& decoder, av1_lane& lane, int32_t count, int32_t k );

	int32_t av1_subexp_ref ( av1_decoder& decoder, av1_lane& lane, int32_t low, int32_t high, int32_t k, int32_t reference );

	void av1_read_lr_unit ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t row, int32_t col );

	void av1_read_lr ( av1_decoder& decoder, av1_lane& lane, int32_t row, int32_t col, int32_t size );
}