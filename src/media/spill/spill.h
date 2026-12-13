#pragma once

#include "host/files/files.h"

namespace media {
	constexpr int32_t spill_chunk = 32 << 20;

	extern int32_t spill_threshold;

	struct spill {
		host::file_stream out;
		int64_t base = 0;
		bool on = false;
	};

	bool spill_start ( spill& into, const char* path );

	int64_t spill_at ( const spill& from, const base::list < uint8_t >& buffer );

	void spill_flush ( spill& into, base::list < uint8_t >& buffer, bool always = false );

	void spill_patch ( spill& into, base::list < uint8_t >& buffer, int64_t at, const uint8_t* bytes, int32_t size );

	void spill_number ( spill& into, base::list < uint8_t >& buffer, int64_t at, uint64_t value, int32_t bytes );

	bool spill_finish ( spill& into, base::list < uint8_t >& buffer );
}