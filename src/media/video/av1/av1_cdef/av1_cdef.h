#pragma once

#include "media/video/av1/av1_state/av1_state.h"

namespace media {
	constexpr int8_t av1_cdef_directions [ 8 ] [ 2 ] [ 2 ] = {
		{ { -1, 1 }, { -2, 2 } },
		{ { 0, 1 }, { -1, 2 } },
		{ { 0, 1 }, { 0, 2 } },
		{ { 0, 1 }, { 1, 2 } },
		{ { 1, 1 }, { 2, 2 } },
		{ { 1, 0 }, { 2, 1 } },
		{ { 1, 0 }, { 2, 0 } },
		{ { 1, 0 }, { 2, -1 } }
	};

	int32_t av1_cdef_direction ( const uint16_t* pixels, int32_t stride, int32_t shift, int32_t& variance );

	int32_t av1_constrain ( int32_t diff, int32_t threshold, int32_t damping );

	bool av1_cdef_skip ( av1_decoder& decoder, int32_t row, int32_t col );

	void av1_cdef_block ( av1_decoder& decoder, const av1_frame& source, av1_frame& target, int32_t plane, int32_t row, int32_t col, int32_t direction, int32_t variance, int32_t index );

	struct av1_cdef_job {
		av1_decoder* decoder = nullptr;
		const av1_frame* source = nullptr;
		av1_frame* target = nullptr;
	};

	void av1_cdef_rows ( void* context, int32_t first, int32_t last );

	void av1_cdef_frame ( av1_decoder& decoder, const av1_frame& source, av1_frame& target );
}