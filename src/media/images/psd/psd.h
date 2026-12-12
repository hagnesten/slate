#pragma once

#include "media/images/png/png.h"

namespace media {
	constexpr int32_t psd_side_limit = 30000;

	struct psd_reader {
		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		bool failed = false;
		int32_t parts = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t depth = 8;
		int32_t mode = 3;
	};

	bool psd_is ( const uint8_t* data, int64_t size );

	uint32_t psd_number ( psd_reader& from, int32_t bytes );

	void psd_put ( base::list < uint8_t >& out, uint32_t value, int32_t bytes );

	bool psd_read ( const uint8_t* data, int64_t size, picture& out );

	bool psd_write ( const picture& from, base::list < uint8_t >& out );
}