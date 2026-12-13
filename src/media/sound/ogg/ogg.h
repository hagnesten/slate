#pragma once

#include "media/sound/clip/clip.h"

namespace media {
	struct ogg_packet {
		int64_t at = 0;
		int64_t size = 0;
		int64_t granule = -1;
		bool page_end = false;
		bool stream_end = false;
	};

	bool ogg_is ( const uint8_t* data, int64_t size );

	bool ogg_packets ( const uint8_t* data, int64_t size, base::list < uint8_t >& joined, base::list < ogg_packet >& packets );

	bool ogg_read_opus ( const base::list < uint8_t >& joined, const base::list < ogg_packet >& packets, sound& out );

	bool ogg_read ( const uint8_t* data, int64_t size, sound& out );
}