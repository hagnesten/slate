#pragma once

#include "base/types/types.h"

namespace proof {
	struct share_check {
		volatile int32_t marks [ 997 ] = { };
		volatile int32_t nested = 0;
		volatile int32_t allocated = 0;
		volatile int32_t calls = 0;
	};

	void share_check_rows ( void* context, int32_t first, int32_t last );

	void share_check_inner ( void* context, int32_t first, int32_t last );

	bool threads_cover_every_row ( );

	bool list_grows_and_removes ( );

	bool sound_ring_wraps_and_pads ( );

	bool text_copies_and_moves ( );

	bool writer_formats_numbers ( );

	bool strings_parse_and_convert ( );

	bool math_matches_known_values ( );

	bool memory_returns_every_block ( );
}