#pragma once

#include "media/video/avi/avi.h"

namespace media {
	struct gif_table {
		uint16_t before [ 4096 ] = { };
		uint8_t last [ 4096 ] = { };
		uint8_t stack [ 4097 ] = { };
	};

	bool gif_is ( const uint8_t* data, int64_t size );

	bool gif_unpack ( const base::list < uint8_t >& packed, int32_t start_bits, base::list < uint8_t >& out, int32_t wanted );

	bool gif_read ( const uint8_t* data, int64_t size, film& out );
}