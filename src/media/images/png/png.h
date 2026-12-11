#pragma once

#include "base/list/list.h"

namespace media {
	struct picture {
		int32_t width = 0;
		int32_t height = 0;
		base::list < uint8_t > rgba;
	};

	void png_chunk ( base::list < uint8_t >& out, const char* kind, const uint8_t* data, int32_t size );

	void png_number ( base::list < uint8_t >& out, uint32_t value );

	bool png_write ( const picture& from, bool with_alpha, base::list < uint8_t >& out );

	uint8_t png_predict ( int32_t left, int32_t above, int32_t corner );

	bool png_read ( const uint8_t* data, int64_t size, picture& out );
}