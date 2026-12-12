#pragma once

#include "media/images/png/png.h"

namespace media {
	struct tiff_reader {
		const uint8_t* data = nullptr;
		int64_t size = 0;
		bool little = true;
		int32_t width = 0;
		int32_t height = 0;
		int32_t bits = 8;
		int32_t parts = 1;
		int32_t packing = 1;
		int32_t meaning = 1;
		int32_t rows_per_strip = 0;
		int32_t predictor = 1;
		int32_t extra = 0;
		int32_t planar = 1;
		base::list < uint32_t > offsets;
		base::list < uint32_t > counts;
		base::list < uint16_t > palette;
	};

	bool tiff_is ( const uint8_t* data, int64_t size );

	uint32_t tiff_number ( const tiff_reader& from, int64_t at, int32_t bytes );

	uint32_t tiff_value ( const tiff_reader& from, int64_t entry, int32_t index );

	bool tiff_unpack_bits ( const uint8_t* data, int32_t size, base::list < uint8_t >& out, int32_t wanted );

	bool tiff_unpack_lzw ( const uint8_t* data, int32_t size, base::list < uint8_t >& out, int32_t wanted );

	bool tiff_read ( const uint8_t* data, int64_t size, picture& out );

	bool tiff_write ( const picture& from, base::list < uint8_t >& out );
}