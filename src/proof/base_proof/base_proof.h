#pragma once

#include "base/types/types.h"
#include "base/bigint/bigint.h"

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

	bool sha_all_match ( const uint8_t* data, int64_t size, const char* const* expected );

	bool sha_matches_known_digests ( );

	void big_root ( const base::limbs& number, uint32_t degree, base::limbs& out );

	uint64_t low_bits ( const base::limbs& number );

	bool sha_constants_come_from_primes ( );

	bool memory_returns_every_block ( );
}